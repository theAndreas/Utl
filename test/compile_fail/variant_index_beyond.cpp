// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// An index beyond the alternatives.
//
// Expected: variant: the index is beyond its alternatives

#include <stdint.h>
#include <utl/variant.h>

void Case() {
  utl::variant<uint8_t, char> const value;
  static_cast<void>(value.get_if<2>());
}
