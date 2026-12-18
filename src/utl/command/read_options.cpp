// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

#include "utl/command/read_options.h"

#include <stddef.h>
#include <stdint.h>

#include "utl/charconv.h"
#include "utl/charconv_error.h"
#include "utl/command/command_answer.h"
#include "utl/command/command_error.h"
#include "utl/command/option.h"
#include "utl/config.h"  // IWYU pragma: keep
#include "utl/flash_span.h"
#include "utl/optional.h"
#include "utl/reference_wrapper.h"
#include "utl/string_view.h"

namespace utl {

namespace {

constexpr char kStartOfOption{'-'};
constexpr char kSpace{' '};
// The first and the last char of ASCII that is printed and is no space.
constexpr uint8_t kFirstVisible{0x21u};
constexpr uint8_t kLastVisible{0x7eu};

// Whether `character` can name an option: a char that is printed, no space
// and no `-`, so that the answer that names it keeps its parts apart.
bool IsOptionName(char character) {
  auto const code{static_cast<uint8_t>(character)};
  bool const is_visible{(code >= kFirstVisible) && (code <= kLastVisible)};
  return is_visible && (character != kStartOfOption);
}

// The entry of `name` in `table`, or none.
optional<Option> FindOption(flash_span<Option> table, char name) {
  for (Option const option : table) {
    if (option.name == name) {
      return option;
    }
  }
  return nullopt;
}

// The chars of `text` up to the first `-`, or all of them.
size_t CountUpToOption(string_view text) {
  size_t const start{text.find(kStartOfOption)};
  return (start == string_view::npos) ? text.size() : start;
}

/*
 * How many decimal digits `text` starts with: counted rather than read by
 * from_chars(), whose value is not wanted here, and by its iterators, which a
 * checked build does not check as it checks an index.
 */
size_t CountDigits(string_view text) {
  size_t count{0u};
  for (char const character : text) {
    if ((character < '0') || (character > '9')) {
      break;
    }
    ++count;
  }
  return count;
}

// One reading of the options of a command, so that what each step needs is
// not handed down to each.
class OptionReader {
 public:
  OptionReader(flash_span<Option> table, OptionHandler handler,
               CommandAnswer& answer)
      : table_{table}, handler_{handler}, answer_{answer} {}

  void Read(string_view options) {
    string_view rest{options};
    size_t start{rest.find(kStartOfOption)};
    while (start != string_view::npos) {
      rest.remove_prefix(start + 1u);
      if (rest.empty()) {
        return;
      }
      char const name{rest.front()};
      if (IsOptionName(name)) {
        rest.remove_prefix(1u);
        rest.remove_prefix(ReadArgument(name, rest));
      }
      start = rest.find(kStartOfOption);
    }
  }

 private:
  /*
   * Reads the argument of the option `name` from the front of `argument`, and
   * returns how many chars it took: none for an unknown name, so that the
   * char behind it is read again as any other.
   */
  size_t ReadArgument(char name, string_view argument) {
    optional<Option> const option{FindOption(table_, name)};
    if (!option) {
      answer_.get().PrintError(CommandError::kUnknownOption, name);
      return 0u;
    }
    return ReadOfType(name, option->type, argument);
  }

  // Reads the argument of `name` as `type` takes it, and returns how many
  // chars it took.
  // FN-2: a case for each type, each behind its switch, so the lines grow
  // with the switches but stay flat; -Wswitch asks for every type in one.
  // NOLINTNEXTLINE(readability-function-size)
  size_t ReadOfType(char name, OptionType type, string_view argument) {
    switch (type) {
      case OptionType::kUint8:
        return ReadNumber<uint8_t>(name, argument);
      case OptionType::kUint16:
        return ReadNumber<uint16_t>(name, argument);
      case OptionType::kText:
        return ReadText(name, argument);
#if UTL_COMMAND_OPTION_CHAR
      case OptionType::kChar:
        return ReadChar(name, argument);
#endif
#if UTL_COMMAND_OPTION_INT8
      case OptionType::kInt8:
        return ReadNumber<int8_t>(name, argument);
#endif
#if UTL_COMMAND_OPTION_INT16
      case OptionType::kInt16:
        return ReadNumber<int16_t>(name, argument);
#endif
#if UTL_COMMAND_OPTION_INT32
      case OptionType::kInt32:
        return ReadNumber<int32_t>(name, argument);
#endif
#if UTL_COMMAND_OPTION_INT64
      case OptionType::kInt64:
        return ReadNumber<int64_t>(name, argument);
#endif
#if UTL_COMMAND_OPTION_UINT32
      case OptionType::kUint32:
        return ReadNumber<uint32_t>(name, argument);
#endif
#if UTL_COMMAND_OPTION_UINT64
      case OptionType::kUint64:
        return ReadNumber<uint64_t>(name, argument);
#endif
#if UTL_COMMAND_OPTION_FLOAT
      case OptionType::kFloat:
        return ReadNumber<float>(name, argument);
#endif
    }
    // A type the enum does not name, as a table in flash may hold: an option
    // that cannot be read, as one the table does not hold.
    answer_.get().PrintError(CommandError::kUnknownOption, name);
    return 0u;
  }

  template <typename Number>
  size_t ReadNumber(char name, string_view argument) {
    Number number{};
    from_chars_result const read{
        from_chars(argument.begin(), argument.end(), number)};
    size_t const taken{static_cast<size_t>(read.ptr - argument.begin())};
    if (read.ec.IsOk()) {
      handler_(OptionArgument{name, number});
      return taken;
    }
    if (read.ec == CharconvError::kOutOfRange) {
      answer_.get().PrintError(CommandError::kOutOfRange, name);
      return taken;
    }
    return ReadNegative(name, argument);
  }

  /*
   * Where from_chars() read no number. It takes no minus for an unsigned
   * number, as the standard does. Here a minus before digits is a number below
   * the range, rather than none, and the reading goes on behind its digits:
   * else the minus would be read as the start of the next option. A signed
   * number or a float gets here only without a digit, as from_chars() reads
   * its minus.
   */
  size_t ReadNegative(char name, string_view argument) {
    bool const has_minus{!argument.empty() &&
                         (argument.front() == kStartOfOption)};
    string_view digits{argument};
    digits.remove_prefix(has_minus ? 1u : 0u);
    size_t const digit_count{CountDigits(digits)};
    if (!has_minus || (digit_count == 0u)) {
      answer_.get().PrintError(CommandError::kNoValue, name);
      return 0u;
    }
    answer_.get().PrintError(CommandError::kOutOfRange, name);
    return 1u + digit_count;
  }

#if UTL_COMMAND_OPTION_CHAR
  size_t ReadChar(char name, string_view argument) {
    if (argument.empty() || !IsOptionName(argument.front())) {
      answer_.get().PrintError(CommandError::kNoValue, name);
      return 0u;
    }
    handler_(OptionArgument{name, argument.front()});
    return 1u;
  }
#endif

  size_t ReadText(char name, string_view argument) {
    size_t const taken{CountUpToOption(argument)};
    string_view text{argument};
    text.remove_suffix(argument.size() - taken);
    while (!text.empty() && (text.back() == kSpace)) {
      text.remove_suffix(1u);
    }
    handler_(OptionArgument{name, text});
    return taken;
  }

  flash_span<Option> table_;
  OptionHandler handler_;
  reference_wrapper<CommandAnswer> answer_;
};

}  // namespace

void ReadOptions(string_view options, flash_span<Option> table,
                 OptionHandler handler, CommandAnswer& answer) {
  OptionReader{table, handler, answer}.Read(options);
}

}  // namespace utl
