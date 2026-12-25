// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the tests of test/unit/utl/xorshift32_test.cpp share.

#ifndef UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_XORSHIFT32_FIXTURE_H_
#define UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_XORSHIFT32_FIXTURE_H_

#include <cstdint>

namespace utl_test {

// A seed of 0 takes the state Marsaglia's paper, "Xorshift RNGs" (2003),
// starts from, 2463534242, whose first number it gives as 723471715.
constexpr uint32_t kSeedOfThePaper{0u};

}  // namespace utl_test

#endif  // UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_XORSHIFT32_FIXTURE_H_
