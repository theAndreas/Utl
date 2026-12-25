// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// DivideUp: a division that rounds up.

#include <gtest/gtest.h>
#include <utl/divide_up.h>

#include <limits>
#include <type_traits>

#include "test/support/fixtures/unit/utl/divide_up_fixture.h"

namespace utl_test {
namespace {

TYPED_TEST_SUITE(DivideUpTest, DividedIntegers);

/*!
 * Test that a multiple of the divisor, 0 among them, gives its quotient, not
 * one more.
 */
TYPED_TEST(DivideUpTest, GivesTheQuotientOfAMultiple) {
  EXPECT_EQ(utl::DivideUp<TypeParam>(16u, 8u), TypeParam{2u});
  EXPECT_EQ(utl::DivideUp<TypeParam>(0u, 8u), TypeParam{0u});
}

/*!
 * Test that the least and the greatest remainder round the quotient up by one.
 */
TYPED_TEST(DivideUpTest, RoundsARemainderUp) {
  EXPECT_EQ(utl::DivideUp<TypeParam>(17u, 8u), TypeParam{3u});
  EXPECT_EQ(utl::DivideUp<TypeParam>(23u, 8u), TypeParam{3u});
}

/*!
 * Test that the greatest value of the type is divided right, to which the
 * divisor cannot be added without an overflow.
 */
TYPED_TEST(DivideUpTest, DividesTheGreatestValue) {
  constexpr TypeParam kGreatest{std::numeric_limits<TypeParam>::max()};
  constexpr auto kHalfUp{static_cast<TypeParam>((kGreatest / 2u) + 1u)};

  EXPECT_EQ(utl::DivideUp<TypeParam>(kGreatest, 2u), kHalfUp);
  EXPECT_EQ(utl::DivideUp<TypeParam>(kGreatest, 1u), kGreatest);
  EXPECT_EQ(utl::DivideUp<TypeParam>(kGreatest, kGreatest), TypeParam{1u});
}

/*!
 * Test that the result is of the type divided, not of the int it is computed
 * in.
 */
TYPED_TEST(DivideUpTest, GivesTheTypeItDivides) {
  static_assert(
      std::is_same_v<decltype(utl::DivideUp(TypeParam{1u}, TypeParam{1u})),
                     TypeParam>);
}

/*!
 * Test that the compiler computes the value.
 */
TYPED_TEST(DivideUpTest, IsComputedByTheCompiler) {
  static_assert(utl::DivideUp<TypeParam>(17u, 8u) == 3u);
}

}  // namespace
}  // namespace utl_test
