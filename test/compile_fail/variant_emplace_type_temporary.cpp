// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * emplace() of a type into a temporary variant, which would change nothing
 * and hand out a reference that dangles at the end of the statement
 * (coding-style.md C-16).
 */

// Expected: no matching (member )?function for call to [^(]*emplace

#include <stdint.h>
#include <utl/variant.h>

void Case() {
  uint8_t const& value{
      utl::variant<uint8_t, char>{}.emplace<uint8_t>(uint8_t{1})};
  static_cast<void>(value);
}
