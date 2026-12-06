// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// An element of an array of no elements: there is none to give, where the
// standard leaves it undefined.
//
// Expected: (no match for [^ ]*operator|does not provide a subscript operator)

#include <stdint.h>
#include <utl/array.h>

void Case() {
  utl::array<uint8_t, 0> const none{};
  uint8_t const element{none[0]};
  static_cast<void>(element);
}
