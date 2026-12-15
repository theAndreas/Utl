// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Fuzzes the reading of commands, as a sketch reads them: the input comes
 * through a Stream into a CommandReader, and each line it gives is read by
 * ReadCommand() and its options by ReadOptions(). What must hold for every
 * input: a line is no longer than the reader and holds no LF; a command is
 * none or one up to the last; the options are the end of their line; a text
 * handed on lies within the options, holds no `-` and ends in no space; and
 * the answer is one line of printed chars, its parts apart by one space. It
 * stops at the first that does not hold, which libFuzzer then reports with its
 * input.
 */

#include <Arduino.h>
#include <avr/pgmspace.h>
#include <utl/array.h>
#include <utl/command/command_answer.h>
#include <utl/command/command_reader.h>
#include <utl/command/option.h>
#include <utl/command/read_command.h>
#include <utl/command/read_options.h>
#include <utl/flash_span.h>
#include <utl/string_view.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string>

namespace {

constexpr size_t kLineSize{16};
constexpr uint8_t kLastCommand{9};

constexpr utl::array<utl::Option, 3> kOptions PROGMEM{
    {{'A', utl::OptionType::kUint8},
     {'S', utl::OptionType::kUint16},
     {'T', utl::OptionType::kText}}};

// The input as a Stream, a byte a read().
class InputStream : public Stream {
 public:
  InputStream(uint8_t const* data, size_t size) : data_{data}, size_{size} {}

  int available() override { return static_cast<int>(size_ - position_); }
  int read() override {
    int const next{peek()};
    if (next >= 0) {
      ++position_;
    }
    return next;
  }
  int peek() override {
    if (position_ == size_) {
      return -1;
    }
    return data_[position_];
  }
  // Drops what is printed: the answers go to an Answer.
  size_t write(uint8_t /*c*/) override { return 1; }

 private:
  uint8_t const* data_;
  size_t size_;
  size_t position_{0};
};

// What the answers print.
class Answer : public Print {
 public:
  size_t write(uint8_t c) override {
    text.push_back(static_cast<char>(c));
    return 1;
  }

  std::string text;
};

[[noreturn]] void Fail() {
  std::abort();  // NOLINT(bugprone-unsafe-functions): the fuzzer's report
}

bool Within(utl::string_view part, utl::string_view whole) {
  return (part.begin() >= whole.begin()) && (part.end() <= whole.end());
}

void CheckText(utl::string_view text, utl::string_view options) {
  bool const ends_in_space{!text.empty() && (text.back() == ' ')};
  bool const holds_minus{text.find('-') != utl::string_view::npos};
  bool const outside{!text.empty() && !Within(text, options)};
  if (ends_in_space || holds_minus || outside) {
    Fail();
  }
}

// Returns the command of `line`, after checking the line and it.
utl::Command CheckLine(utl::string_view line) {
  if ((line.size() > kLineSize) ||
      (line.find('\n') != utl::string_view::npos)) {
    Fail();
  }
  utl::Command const command{utl::ReadCommand(line, kLastCommand)};
  bool const beyond_last{command.number > kLastCommand};
  bool const options_elsewhere{!command.options.empty() &&
                               ((command.options.end() != line.end()) ||
                                (command.options.front() != ' '))};
  if (beyond_last || options_elsewhere) {
    Fail();
  }
  return command;
}

// Whether `answer` holds a char that is not printed: a control char, or a
// byte beyond ASCII.
bool HoldsUnprinted(std::string const& answer) {
  return std::any_of(answer.begin(), answer.end(), [](char character) {
    auto const code{static_cast<unsigned char>(character)};
    return (code < 0x20u) || (code > 0x7eu);
  });
}

// Checks that the answer is one line of parts apart by a single space, each
// of chars that are printed: an option's name among them.
void CheckAnswer(std::string const& answer) {
  bool const edge_space{!answer.empty() &&
                        ((answer.front() == ' ') || (answer.back() == ' '))};
  bool const double_space{answer.find("  ") != std::string::npos};
  if (edge_space || double_space || HoldsUnprinted(answer)) {
    Fail();
  }
}

}  // namespace

// NOLINTNEXTLINE(readability-identifier-naming): libFuzzer's name
extern "C" int LLVMFuzzerTestOneInput(uint8_t const* data, size_t size) {
  InputStream in{data, size};
  utl::CommandReader<kLineSize> reader;
  while (reader.Read(in)) {
    utl::string_view const line{reader.line()};
    utl::Command const command{CheckLine(line)};
    Answer printed;
    utl::CommandAnswer answer{printed};
    auto check{[&command](utl::OptionArgument const& argument) {
      utl::string_view const* const text{
          argument.value.get_if<utl::string_view>()};
      if (text != nullptr) {
        CheckText(*text, command.options);
      }
    }};
    utl::ReadOptions(command.options, utl::flash_span<utl::Option>{kOptions},
                     check, answer);
    CheckAnswer(printed.text);
  }
  return 0;
}
