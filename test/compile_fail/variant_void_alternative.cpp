// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// void as an alternative, which holds no value.
//
// Expected: variant: no reference, array, function or void among its types

#include <stdint.h>
#include <utl/variant.h>

void Case() {
  utl::variant<void, char> const value;
  static_cast<void>(value);
}
