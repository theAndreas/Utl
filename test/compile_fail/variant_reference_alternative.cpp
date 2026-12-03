// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// A reference as an alternative, which a union cannot hold.
//
// Expected: variant: no reference, array, function, void or volatile

#include <stdint.h>
#include <utl/variant.h>

uint8_t byte{0};

void Case() {
  utl::variant<uint8_t&, char> const value{byte};
  static_cast<void>(value);
}
