// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// A reader of no room, which would hold no char of a line.
//
// Expected: CommandReader: a line holds one char at least

#include <utl/command/command_reader.h>

void Case() {
  utl::CommandReader<0> const reader;
  static_cast<void>(reader);
}
