// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The table of an enum without kCount, which says how many codes there are:
// without it, a code added later could lie beyond the table.
//
// Expected: kCount

#include <stdint.h>
#include <utl/error_group.h>

enum class NoCountError : uint8_t { kFirst, kSecond };

void Case() {
  static char const kName[]{"none"};
  utl::ErrorTable<NoCountError> const table{kName};
  static_cast<void>(table);
}
