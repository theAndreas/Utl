// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The limits of long double, which the standard has: H-7 keeps it out, as its
// width differs between targets more than any other type's.
//
// Expected: numeric_limits: Number is an integer other than bool

#include <utl/limits.h>

int Case() { return utl::numeric_limits<long double>::digits; }
