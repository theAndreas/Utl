// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the tests of test/unit/utl/clamp_test.cpp share.

#ifndef UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_CLAMP_FIXTURE_H_
#define UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_CLAMP_FIXTURE_H_

#include <gtest/gtest.h>

#include <cstdint>

namespace utl_test {

template <typename Value>
class ClampOfAnIntegerTest : public testing::Test {};

using ClampedIntegers = testing::Types<uint8_t, int8_t, uint16_t, int16_t,
                                       uint32_t, int32_t, uint64_t, int64_t>;

/*
 * A mark that compares by operator< alone, all std::clamp asks of a type, with
 * a name the comparison leaves out, which tells two equal marks apart.
 */
struct Mark {
  uint8_t value;
  char name;

  friend constexpr bool operator<(Mark const& lhs, Mark const& rhs) {
    return lhs.value < rhs.value;
  }
};

}  // namespace utl_test

#endif  // UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_CLAMP_FIXTURE_H_
