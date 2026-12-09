// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// from_chars() into a double, which coding-style.md H-7 leaves out: its width
// differs between the targets.
//
// Expected: a double not at all

#include <utl/charconv.h>

void Case() {
  char const text[] = "1";
  double value{0.0};
  static_cast<void>(utl::from_chars(text, text + 1, value));
}
