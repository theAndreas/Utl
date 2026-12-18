// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * A visitor that takes the alternative of a temporary variant by a reference
 * it may return: the reference would dangle at the end of the statement
 * (coding-style.md C-16). Of a temporary, visit() passes an rvalue, which an
 * Alternative& does not take.
 */

// Expected: variant: visit's visitor takes each alternative

#include <stdint.h>
#include <utl/variant.h>

struct Tick {
  uint32_t ms;
};

struct IntoTheAlternative {
  uint32_t& operator()(Tick& tick) const { return tick.ms; }
};

void Case() {
  uint32_t& ms{utl::variant<Tick>{}.visit(IntoTheAlternative{})};
  static_cast<void>(ms);
}
