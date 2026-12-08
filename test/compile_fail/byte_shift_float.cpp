// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// A shift is by a whole number of bits.
//
// Expected: byte: a shift's count is a bool or an integer

#include <utl/byte.h>

void Case() { static_cast<void>(utl::byte{} << 1.0F); }
