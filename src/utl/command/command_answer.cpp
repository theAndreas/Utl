// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

#include "utl/command/command_answer.h"

#include <Arduino.h>
#include <stdint.h>

#include "utl/command/command_error.h"
#include "utl/flash_string_view.h"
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
  // A uint16_t, as the field of a sketch most often is: a sketch then carries
  // one writer of digits rather than one of each width. So does PrintError().
  Write(uint16_t{number});
}

void CommandAnswer::PrintField(char name, string_view text) {
  StartField(name);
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

void CommandAnswer::PrintError(ErrorSource source, uint8_t code) {
  StartField(source.name);
  Write(uint16_t{source.number});
  out_(kOptionOfError);
  Write(F("Error="));
  Write(uint16_t{code});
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

void CommandAnswer::StartField(char name) {
  Separate();
  out_(name);
  out_(kAssignment);
}

void CommandAnswer::StartField(__FlashStringHelper const* name) {
  Separate();
  Write(name);
  out_(kAssignment);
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

}  // namespace utl
