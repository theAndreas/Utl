// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * A uint8_t clamped between two bounds of int: Clamp() takes one type, as
 * Min() does, so that the caller converts and no comparison of a signed with an
 * unsigned value slips in.
 */

// Expected: no matching function for call to [^ ]*Clamp

#include <stdint.h>
#include <utl/clamp.h>

uint8_t Case(uint8_t reading) { return utl::Clamp(reading, 5, 9); }
