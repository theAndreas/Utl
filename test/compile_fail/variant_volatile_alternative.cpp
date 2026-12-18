// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * A volatile alternative, as for data shared with an interrupt: the variant
 * would only seem to keep it so, as its index is no volatile, and copying and
 * comparing read the alternative as any other (H-6). Data an interrupt shares
 * is a volatile of its own, read in a critical section.
 */

// Expected: variant: no reference, array, function, void or volatile

#include <stdint.h>
#include <utl/variant.h>

void Case() {
  utl::variant<uint8_t volatile, char> const value;
  static_cast<void>(value);
}
