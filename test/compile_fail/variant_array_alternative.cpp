// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// An array as an alternative, which can be neither copied into place nor
// assigned as a value.
//
// Expected: variant: no reference, array, function or void among its types

#include <stdint.h>
#include <utl/variant.h>

void Case() {
  utl::variant<uint8_t[3], char> const value;
  static_cast<void>(value);
}
