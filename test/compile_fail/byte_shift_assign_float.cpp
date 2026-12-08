// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// A shift that assigns is by a whole number of bits too.
//
// Expected: byte: a shift's count is a bool or an integer

#include <utl/byte.h>

void Case() {
  utl::byte value{};
  value >>= 1.0F;
}
