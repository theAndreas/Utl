// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the tests of test/unit/utl/reference_wrapper_test.cpp share.

#ifndef UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_REFERENCE_WRAPPER_FIXTURE_H_
#define UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_REFERENCE_WRAPPER_FIXTURE_H_

namespace utl_test {

// A class and one derived from it, named apart from the Base and Derived of
// other tests, as the fixtures of all tests share one program.
struct WrappedBase {
  int id{0};
};
struct WrappedDerived : WrappedBase {};

}  // namespace utl_test

#endif  // UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_REFERENCE_WRAPPER_FIXTURE_H_
