// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// A type that is none of the alternatives, asked for.
//
// Expected: variant: the type is none of its alternatives

#include <stdint.h>
#include <utl/variant.h>

bool Case() {
  utl::variant<uint8_t, char> const value;
  return value.holds_alternative<int16_t>();
}
