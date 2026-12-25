// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the tests of test/unit/utl/divide_up_test.cpp share.

#ifndef UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_DIVIDE_UP_FIXTURE_H_
#define UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_DIVIDE_UP_FIXTURE_H_

#include <gtest/gtest.h>

#include <cstdint>

namespace utl_test {

template <typename Unsigned>
class DivideUpTest : public testing::Test {};

using DividedIntegers = testing::Types<uint8_t, uint16_t, uint32_t, uint64_t>;

}  // namespace utl_test

#endif  // UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_DIVIDE_UP_FIXTURE_H_
