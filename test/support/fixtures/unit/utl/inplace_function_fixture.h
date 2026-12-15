// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the tests of test/unit/utl/inplace_function_test.cpp share.

#ifndef UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_INPLACE_FUNCTION_FIXTURE_H_
#define UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_INPLACE_FUNCTION_FIXTURE_H_

namespace utl_test {

inline int Twice(int value) { return 2 * value; }

}  // namespace utl_test

#endif  // UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_INPLACE_FUNCTION_FIXTURE_H_
