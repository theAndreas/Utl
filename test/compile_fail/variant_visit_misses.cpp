// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// A visitor that does not take each alternative, as one that misses a case.
//
// Expected: variant: visit's visitor takes each alternative

#include <stdint.h>
#include <utl/variant.h>

struct OnlyBytes {
  void operator()(uint8_t) const {}
};

void Case() {
  utl::variant<uint8_t, char const*> const value;
  value.visit(OnlyBytes{});
}
