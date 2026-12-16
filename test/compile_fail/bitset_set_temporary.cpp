// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// A bit set in a temporary bitset: the reference set() returns would dangle at
// the end of the statement (coding-style.md C-16).
//
// Expected: deleted (member )?function [^(]*set

#include <utl/bitset.h>

void Case() {
  utl::bitset<8>& bits{utl::bitset<8>{}.set(3)};
  static_cast<void>(bits);
}
