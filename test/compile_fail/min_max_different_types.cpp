// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Two values of different types, a uint8_t and an int, which the AVR core's
 * macro min() compares as they come: Min() takes one type, so that the caller
 * converts and no comparison of a signed with an unsigned value slips in.
 */

// Expected: no matching function for call to [^ ]*Min

#include <stdint.h>
#include <utl/min_max.h>

int Case(uint8_t reading) { return utl::Min(reading, 5); }
