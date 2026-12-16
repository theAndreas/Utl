// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the tests of test/unit/utl/byte_test.cpp share.

#ifndef UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_BYTE_FIXTURE_H_
#define UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_BYTE_FIXTURE_H_

#include <type_traits>
#include <utility>

namespace utl_test {

// Whether a + b compiles for an A and a B: a byte is no number.
template <typename A, typename B, typename = void>
struct HasPlus : std::false_type {};
template <typename A, typename B>
struct HasPlus<A, B,
               std::void_t<decltype(std::declval<A>() + std::declval<B>())>>
    : std::true_type {};

}  // namespace utl_test

#endif  // UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_BYTE_FIXTURE_H_
