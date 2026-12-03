// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// A visitor that returns another type for each alternative.
//
// Expected: variant: visit's visitor returns one type for every alternative

#include <stdint.h>
#include <utl/variant.h>

struct Mixed {
  bool operator()(uint8_t) const { return true; }
  char operator()(char const*) const { return 'c'; }
};

void Case() {
  utl::variant<uint8_t, char const*> const value;
  static_cast<void>(value.visit(Mixed{}));
}
