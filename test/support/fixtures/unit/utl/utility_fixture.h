// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the tests of test/unit/utl/utility_test.cpp share.

#ifndef UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_UTILITY_FIXTURE_H_
#define UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_UTILITY_FIXTURE_H_

#include <cstdint>

namespace utl_test {

enum class Mode : uint8_t { kOff = 0, kOn = 1, kLast = 255 };
enum class Offset : int8_t { kLeast = -128, kNone = 0, kMost = 127 };

}  // namespace utl_test

#endif  // UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_UTILITY_FIXTURE_H_
