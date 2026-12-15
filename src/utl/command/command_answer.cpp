// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

#include "utl/command/command_answer.h"

#include <Arduino.h>
#include <stdint.h>

#include "utl/command/command_error.h"
#include "utl/string_view.h"
#include "utl/utility.h"

namespace utl {

namespace {

constexpr char kSeparator{' '};
constexpr char kAssignment{'='};
constexpr char kOptionOfError{':'};

}  // namespace

void CommandAnswer::PrintCommand(uint8_t number) {
  Separate();
  out_.get().print(static_cast<unsigned int>(number));
}

// FN-16: the swap is deleted in the header, so it does not compile.
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
void CommandAnswer::PrintField(char name, uint16_t value) {
  Separate();
  out_.get().print(name);
  out_.get().print(kAssignment);
  out_.get().print(static_cast<unsigned int>(value));
}

void CommandAnswer::PrintField(char name, string_view text) {
  Separate();
  out_.get().print(name);
  out_.get().print(kAssignment);
  for (char const character : text) {
    out_.get().print(character);
  }
}

void CommandAnswer::PrintError(CommandError error) {
  PrintError(to_underlying(error));
}

void CommandAnswer::PrintError(CommandError error, char option) {
  PrintError(to_underlying(error), option);
}

void CommandAnswer::PrintError(uint8_t code) {
  Separate();
  out_.get().print(F("Error="));
  out_.get().print(static_cast<unsigned int>(code));
}

// FN-16: the swap is deleted in the header, so it does not compile.
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
void CommandAnswer::PrintError(uint8_t code, char option) {
  PrintError(code);
  out_.get().print(kOptionOfError);
  out_.get().print(option);
}

void CommandAnswer::End() {
  out_.get().println();
  is_first_ = true;
}

void CommandAnswer::Separate() {
  if (!is_first_) {
    out_.get().print(kSeparator);
  }
  is_first_ = false;
}

}  // namespace utl
