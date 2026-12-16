// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the tests of test/unit/utl/constant_wrapper_test.cpp share.

#ifndef UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_CONSTANT_WRAPPER_FIXTURE_H_
#define UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_CONSTANT_WRAPPER_FIXTURE_H_

#include <cstdint>

namespace utl_test {

inline int Twice(int value) { return 2 * value; }

// An object whose member function a wrapper takes, which counts its calls.
struct MemberCounter {
  int Next() { return ++count; }
  int count{0};
};

inline constexpr uint8_t kAnswer{42};

// A template of two parameters, so that its name holds a comma outside
// parentheses.
template <typename A, typename B>
struct TwoTypeTemplate {
  static int First() { return 1; }
};

}  // namespace utl_test

#endif  // UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_CONSTANT_WRAPPER_FIXTURE_H_
