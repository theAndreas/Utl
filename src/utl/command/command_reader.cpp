// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

#include "utl/command/command_reader.h"

#include <Arduino.h>

#include "utl/span.h"

namespace utl {
namespace internal {

namespace {

constexpr char kEndOfLine{'\n'};
constexpr char kCarriageReturn{'\r'};

// Keeps `character` behind the line, or marks the line as too long where the
// buffer is full.
void Keep(span<char> buffer, CommandLineState& state, char character) {
  if (state.length < buffer.size()) {
    buffer[state.length] = character;
    ++state.length;
  } else {
    state.is_too_long = true;
  }
}

}  // namespace

/*
 * Not part of the template, so that each size of a reader shares one copy of
 * it. A line that ended is started anew here, at the next call, rather than
 * when it ends, so that line() holds it until then.
 */
bool ReadCommandLine(Stream& in, span<char> buffer, CommandLineState& state) {
  if (state.is_complete) {
    state = CommandLineState{};
  }
  int read{in.read()};
  while (read >= 0) {
    char const character{static_cast<char>(read)};
    if (character == kEndOfLine) {
      state.is_complete = true;
      return true;
    }
    if (state.has_carriage_return) {
      Keep(buffer, state, kCarriageReturn);
    }
    state.has_carriage_return = (character == kCarriageReturn);
    if (!state.has_carriage_return) {
      Keep(buffer, state, character);
    }
    read = in.read();
  }
  return false;
}

}  // namespace internal
}  // namespace utl
