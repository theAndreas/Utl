// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The limits of an enum, which the standard gives as zeros: those of the type
// that holds it are what a sketch means, through to_underlying().
//
// Expected: numeric_limits: Number is an integer other than bool

#include <stdint.h>
#include <utl/limits.h>

enum class Mode : uint8_t { kOff, kOn };

Mode Case() { return utl::numeric_limits<Mode>::Max(); }
