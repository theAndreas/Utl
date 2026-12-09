// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The limits of __int128, which a 64-bit host has: wider than uint64_t, of
// which the limits of an integer are worked out.
//
// Expected: numeric_limits: Number is an integer other than bool, of 64 bits

#include <utl/limits.h>

__extension__ using Wide = __int128;

int Case() { return utl::numeric_limits<Wide>::digits; }
