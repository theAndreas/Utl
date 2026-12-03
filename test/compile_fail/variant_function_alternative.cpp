// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// A function type as an alternative, which holds no value; a function is held
// as a pointer to it, or in an inplace_function.
//
// Expected: variant: no reference, array, function or void among its types

#include <utl/variant.h>

void Case() {
  utl::variant<void(), char> const value;
  static_cast<void>(value);
}
