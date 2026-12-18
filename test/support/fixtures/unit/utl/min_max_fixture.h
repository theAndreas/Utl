// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the tests of test/unit/utl/min_max_test.cpp share.

#ifndef UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_MIN_MAX_FIXTURE_H_
#define UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_MIN_MAX_FIXTURE_H_

#include <cstdint>

namespace utl_test {

/*
 * A type that compares by operator< alone, as the standard asks of T, with a
 * name that the comparison leaves out, so that two equal ranks can be told
 * apart.
 */
struct Rank {
  uint8_t value;
  char name;

  friend constexpr bool operator<(Rank const& lhs, Rank const& rhs) {
    return lhs.value < rhs.value;
  }
};

}  // namespace utl_test

#endif  // UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_MIN_MAX_FIXTURE_H_
