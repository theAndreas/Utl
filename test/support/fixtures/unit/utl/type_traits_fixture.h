// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the tests of test/unit/utl/type_traits_test.cpp share.

#ifndef UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_TYPE_TRAITS_FIXTURE_H_
#define UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_TYPE_TRAITS_FIXTURE_H_

#include <gtest/gtest.h>
#include <utl/type_traits.h>

#include <type_traits>

namespace utl_test {

struct Parent {};
struct Child : Parent {};

// Ours, and that the standard's says the same.
template <typename BaseType, typename DerivedType>
bool IsBaseOf() {
  bool const ours{utl::is_base_of<BaseType, DerivedType>::value};
  EXPECT_EQ(ours, (std::is_base_of_v<BaseType, DerivedType>));
  return ours;
}

}  // namespace utl_test

#endif  // UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_TYPE_TRAITS_FIXTURE_H_
