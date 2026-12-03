// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// A variant of one type twice, whose alternatives its type could not name.
//
// Expected: variant: each type once

#include <stdint.h>
#include <utl/variant.h>

void Case() {
  utl::variant<uint8_t, uint8_t> const value;
  static_cast<void>(value);
}
