// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// An integer is no enum: it has no underlying type to convert to.
//
// Expected: to_underlying: only an enum has an underlying type

#include <stdint.h>
#include <utl/utility.h>

void Case() {
  uint8_t const value{3};
  static_cast<void>(utl::to_underlying(value));
}
