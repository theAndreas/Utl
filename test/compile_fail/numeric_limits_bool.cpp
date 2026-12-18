// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * The limits of bool, which the standard gives as of a one-bit integer: a
 * sketch has no use for them, and a bool taken for a number is more likely a
 * mistake than meant, so numeric_limits refuses it.
 */

// Expected: numeric_limits: Number is an integer other than bool

#include <utl/limits.h>

bool Case() { return utl::numeric_limits<bool>::Max(); }
