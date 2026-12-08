// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// A float is no integer: a byte's bits are no fraction.
//
// Expected: to_integer: Integer is a bool or an integer

#include <utl/byte.h>

void Case() { static_cast<void>(utl::to_integer<float>(utl::byte{})); }
