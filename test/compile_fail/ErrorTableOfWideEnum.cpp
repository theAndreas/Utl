// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// An enum of more than a byte: its codes beyond 255 would overlap those below,
// as a code is a uint8_t.
//
// Expected: ErrorTable: the codes are an enum of uint8_t

#include <stdint.h>
#include <utl/error_group.h>

enum class WideError : uint16_t { kFirst, kCount };

void Case() {
  static char const kName[]{"wide"};
  utl::ErrorTable<WideError> const table{kName};
  static_cast<void>(table);
}
