// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// A value that would narrow to each alternative: an int32_t to a uint8_t and
// to a uint16_t, as in C++20, on every target, as neither is as wide.
//
// Expected: no matching (function for call to [^(]*variant|constructor)

#include <stdint.h>
#include <utl/variant.h>

void Case() {
  utl::variant<uint8_t, uint16_t> const value{int32_t{300}};
  static_cast<void>(value);
}
