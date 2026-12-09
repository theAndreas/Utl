// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The address of the alternative of a temporary variant, by its index: it
// would dangle at the end of the statement (coding-style.md C-16).
//
// Expected: deleted (member )?function [^(]*get_if

#include <stdint.h>
#include <utl/variant.h>

void Case() {
  uint8_t const* value{utl::variant<uint8_t, char>{}.get_if<0>()};
  static_cast<void>(value);
}
