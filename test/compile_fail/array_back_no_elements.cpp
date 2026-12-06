// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The last element of an array of no elements: there is none to give, where
// the standard leaves it undefined.
//
// Expected: no member named [^ ]*back

#include <stdint.h>
#include <utl/array.h>

void Case() {
  utl::array<uint8_t, 0> const none{};
  uint8_t const element{none.back()};
  static_cast<void>(element);
}
