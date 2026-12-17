// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// A bitset of no bits, which has no last byte to keep its bits beyond N in.
//
// Expected: bitset: N is at least 1

#include <utl/bitset.h>

void Case() {
  utl::bitset<0> const bits;
  static_cast<void>(bits);
}
