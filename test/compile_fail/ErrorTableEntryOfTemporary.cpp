// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The entry of a temporary table, which would dangle at the end of the
// statement.
//
// Expected: deleted (member )?function [^(]*entry

#include <stdint.h>
#include <utl/error_group.h>

enum class TemporaryError : uint8_t { kFirst, kCount };

void Case() {
  static char const kName[]{"temporary"};
  auto const* const entry{
      utl::ErrorTable<TemporaryError>{kName}.entry(TemporaryError::kFirst)};
  static_cast<void>(entry);
}
