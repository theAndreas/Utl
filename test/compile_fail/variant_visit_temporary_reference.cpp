// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * visit() of a temporary variant with a visitor that takes the alternative by
 * a const& and returns a reference into it: the reference would dangle at the
 * end of the statement (coding-style.md C-16).
 */

// Expected: variant: visit of a temporary returns no reference

#include <stdint.h>
#include <utl/variant.h>

struct Tick {
  uint32_t ms;
};

struct IntoTheAlternative {
  uint32_t const& operator()(Tick const& tick) const { return tick.ms; }
};

void Case() {
  uint32_t const& ms{utl::variant<Tick>{}.visit(IntoTheAlternative{})};
  static_cast<void>(ms);
}
