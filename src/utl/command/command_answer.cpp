// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

#include "utl/command/command_answer.h"

#include <Arduino.h>
#include <stdint.h>

#include "utl/array.h"
#include "utl/charconv.h"
#include "utl/command/command_error.h"
#include "utl/flash_string_view.h"
#include "utl/limits.h"
#include "utl/result.h"
#include "utl/span.h"
#include "utl/string_view.h"
#include "utl/utility.h"

namespace utl {

namespace {

constexpr char kSeparator{' '};
constexpr char kAssignment{'='};
constexpr char kOptionOfError{':'};
constexpr char kCarriageReturn{'\r'};
constexpr char kLineFeed{'\n'};

}  // namespace

namespace internal {

void WriteToPrint(Print& out, char character) {
  out.write(static_cast<uint8_t>(character));
}

}  // namespace internal

void CommandAnswer::PrintCommand(uint8_t number) {
  Separate();
  Write(uint16_t{number});
}

// FN-16: the swap is deleted in the header, so it does not compile.
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
void CommandAnswer::PrintField(char name, uint16_t value) {
  Separate();
  out_(name);
  out_(kAssignment);
  Write(value);
}

void CommandAnswer::PrintField(char name, string_view text) {
  Separate();
  out_(name);
  out_(kAssignment);
  Write(text);
}

void CommandAnswer::PrintError(CommandError error) {
  PrintError(to_underlying(error));
}

void CommandAnswer::PrintError(CommandError error, char option) {
  PrintError(to_underlying(error), option);
}

void CommandAnswer::PrintError(uint8_t code) {
  Separate();
  Write(F("Error="));
  Write(uint16_t{code});
}

// FN-16: the swap is deleted in the header, so it does not compile.
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
void CommandAnswer::PrintError(uint8_t code, char option) {
  PrintError(code);
  out_(kOptionOfError);
  out_(option);
}

void CommandAnswer::End() {
  out_(kCarriageReturn);
  out_(kLineFeed);
  is_first_ = true;
}

void CommandAnswer::Separate() {
  if (!is_first_) {
    out_(kSeparator);
  }
  is_first_ = false;
}

void CommandAnswer::Write(string_view text) {
  for (char const character : text) {
    out_(character);
  }
}

void CommandAnswer::Write(__FlashStringHelper const* text) {
  for (char const character : flash_string_view{text}) {
    out_(character);
  }
}

void CommandAnswer::Write(uint16_t number) {
  // The most digits a uint16_t has.
  // NOLINTNEXTLINE(build/include_what_you_use): utl's, not <limits>
  array<char, numeric_limits<uint16_t>::digits10 + 1> digits{};
  // Cannot fail, as the buffer holds the longest a uint16_t is; nothing is
  // written if it did.
  Write(to_chars(span<char>{digits}, number).ValueOr(string_view{}));
}

}  // namespace utl
