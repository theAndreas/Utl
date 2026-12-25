// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Two values of int, of which a negative one would round toward 0 rather than
 * up: DivideUp() takes an unsigned type alone.
 */

// Expected: DivideUp: Unsigned is an unsigned integer other than bool

#include <utl/divide_up.h>

int Case(int offset) { return utl::DivideUp(offset, 8); }
