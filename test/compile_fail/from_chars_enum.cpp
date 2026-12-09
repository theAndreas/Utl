// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// from_chars() into an unscoped enum, which converts to an integer but is
// none: its own message, not one of a function it calls.
//
// Expected: from_chars: T is an integer other than bool

#include <utl/charconv.h>

enum Color { kRed, kGreen };

void Case() {
  char const text[] = "1";
  Color value{kRed};
  static_cast<void>(utl::from_chars(text, text + 1, value));
}
