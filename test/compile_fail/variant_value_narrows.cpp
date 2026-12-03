// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// A value that would narrow to each alternative: the int 5 to a uint8_t and to
// an int16_t, as in C++20.
//
// Expected: no matching (function for call to [^(]*variant|constructor)

#include <stdint.h>
#include <utl/variant.h>

void Case() {
  utl::variant<uint8_t, int16_t> const value{5};
  static_cast<void>(value);
}
