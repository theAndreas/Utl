// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// A table of a null name: a group is named by an array of chars.
//
// Expected: deleted (function|constructor)

#include <stdint.h>
#include <utl/error_group.h>

enum class NullError : uint8_t { kFirst, kCount };

void Case() {
  utl::ErrorTable<NullError> const table{nullptr};
  static_cast<void>(table);
}
