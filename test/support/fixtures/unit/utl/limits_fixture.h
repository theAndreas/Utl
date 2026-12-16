// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the tests of test/unit/utl/limits_test.cpp share.

#ifndef UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_LIMITS_FIXTURE_H_
#define UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_LIMITS_FIXTURE_H_

#include <gtest/gtest.h>

#include <cstdint>

namespace utl_test {

template <typename T>
class LimitsTest : public ::testing::Test {};

// The named integer types, tested beside the fixed-width ones, which are
// aliases of some of them, of others on each target. Named once here, as
// runtime/int and google-runtime-int ask for the fixed-width types instead.
using Short = short;  // NOLINT(runtime/int, google-runtime-int)
using UnsignedShort =
    unsigned short;                  // NOLINT(runtime/int, google-runtime-int)
using Long = long;                   // NOLINT(runtime/int, google-runtime-int)
using UnsignedLong = unsigned long;  // NOLINT(runtime/int, google-runtime-int)
using LongLong = long long;          // NOLINT(runtime/int, google-runtime-int)
using UnsignedLongLong =
    unsigned long long;  // NOLINT(runtime/int, google-runtime-int)

using Types =
    ::testing::Types<char, signed char, unsigned char, wchar_t, char16_t,
                     char32_t, Short, UnsignedShort, int, unsigned int, Long,
                     UnsignedLong, LongLong, UnsignedLongLong, int8_t, uint8_t,
                     int16_t, uint16_t, int32_t, uint32_t, int64_t, uint64_t,
                     float, double>;

}  // namespace utl_test

#endif  // UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_LIMITS_FIXTURE_H_
