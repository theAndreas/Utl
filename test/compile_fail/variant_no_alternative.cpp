// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// A variant of no alternative, which could hold nothing.
//
// Expected: variant: at least one alternative

#include <utl/variant.h>

void Case() {
  utl::variant<> const value;
  static_cast<void>(value);
}
