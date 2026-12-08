// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// An enum is no integer, though a static_cast would make one of a byte.
//
// Expected: to_integer: Integer is a bool or an integer

#include <stdint.h>
#include <utl/byte.h>

enum class Mode : uint8_t { kOff, kOn };

void Case() { static_cast<void>(utl::to_integer<Mode>(utl::byte{})); }
