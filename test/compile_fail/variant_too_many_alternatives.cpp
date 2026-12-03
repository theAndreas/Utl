// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// A variant of 256 alternatives, one more than its index of a byte counts.
//
// Expected: variant: at most 255 alternatives

#include <utl/variant.h>

template <int kNumber>
struct Alternative {};

// 4, 16, 64 and 256 alternatives, each of its own number.
#define UTL_FOUR(n) \
  Alternative<n>, Alternative<n + 1>, Alternative<n + 2>, Alternative<n + 3>
#define UTL_SIXTEEN(n) \
  UTL_FOUR(n), UTL_FOUR(n + 4), UTL_FOUR(n + 8), UTL_FOUR(n + 12)
#define UTL_SIXTY_FOUR(n) \
  UTL_SIXTEEN(n), UTL_SIXTEEN(n + 16), UTL_SIXTEEN(n + 32), UTL_SIXTEEN(n + 48)

void Case() {
  utl::variant<UTL_SIXTY_FOUR(0), UTL_SIXTY_FOUR(64), UTL_SIXTY_FOUR(128),
               UTL_SIXTY_FOUR(192)> const value;
  static_cast<void>(value);
}
