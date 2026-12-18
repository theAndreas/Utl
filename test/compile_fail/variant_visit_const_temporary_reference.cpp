// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * visit() of a const temporary variant with a visitor that returns a
 * reference into the alternative: it would dangle at the end of the statement
 * (coding-style.md C-16), as of one that is not const.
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

// Declared only, as the case is only compiled.
utl::variant<Tick> const MakeConst();

void Case() {
  uint32_t const& ms{MakeConst().visit(IntoTheAlternative{})};
  static_cast<void>(ms);
}
