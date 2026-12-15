// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

#include "utl/command/read_command.h"

#include <stddef.h>
#include <stdint.h>

#include "utl/charconv.h"
#include "utl/string_view.h"

namespace utl {

namespace {

constexpr char kStartOfOptions{' '};

// The number at the start of `line`, or kNoCommand. A number beyond a byte is
// out of range for from_chars(), and so no command, as one beyond the last.
uint8_t ReadNumber(string_view line, uint8_t last_number) {
  uint8_t number{kNoCommand};
  from_chars_result const read{from_chars(line.begin(), line.end(), number)};
  bool const is_command{read.ec.IsOk() && (number <= last_number)};
  return is_command ? number : kNoCommand;
}

// The rest of `line` from its first space on, or an empty view at its end.
string_view FindOptions(string_view line) {
  size_t const start{line.find(kStartOfOptions)};
  size_t const skipped{(start == string_view::npos) ? line.size() : start};
  string_view options{line};
  options.remove_prefix(skipped);
  return options;
}

}  // namespace

Command ReadCommand(string_view line, uint8_t last_number) {
  return Command{ReadNumber(line, last_number), FindOptions(line)};
}

}  // namespace utl
