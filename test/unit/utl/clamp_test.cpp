// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Clamp: a value kept within two bounds, as std::clamp.

#include <gtest/gtest.h>
#include <utl/clamp.h>

#include <cstdint>
#include <limits>
#include <type_traits>

#include "test/support/fixtures/unit/utl/clamp_fixture.h"

namespace utl_test {
namespace {

TYPED_TEST_SUITE(ClampOfAnIntegerTest, ClampedIntegers);

/*!
 * Test that a value between the bounds is kept as it is.
 */
TYPED_TEST(ClampOfAnIntegerTest, KeepsAValueWithin) {
  EXPECT_EQ(utl::Clamp<TypeParam>(5, 2, 9), TypeParam{5});
}

/*!
 * Test that a value one below the least gives the least.
 */
TYPED_TEST(ClampOfAnIntegerTest, RaisesAValueBelowToTheLeast) {
  EXPECT_EQ(utl::Clamp<TypeParam>(1, 2, 9), TypeParam{2});
}

/*!
 * Test that a value one above the most gives the most.
 */
TYPED_TEST(ClampOfAnIntegerTest, LowersAValueAboveToTheMost) {
  EXPECT_EQ(utl::Clamp<TypeParam>(10, 2, 9), TypeParam{9});
}

/*!
 * Test that a value at either bound is kept, as it lies within.
 */
TYPED_TEST(ClampOfAnIntegerTest, KeepsAValueAtEitherBound) {
  EXPECT_EQ(utl::Clamp<TypeParam>(2, 2, 9), TypeParam{2});
  EXPECT_EQ(utl::Clamp<TypeParam>(9, 2, 9), TypeParam{9});
}

/*!
 * Test that two equal bounds give their one value, whatever is clamped.
 */
TYPED_TEST(ClampOfAnIntegerTest, GivesTheOneValueOfEqualBounds) {
  EXPECT_EQ(utl::Clamp<TypeParam>(1, 4, 4), TypeParam{4});
  EXPECT_EQ(utl::Clamp<TypeParam>(9, 4, 4), TypeParam{4});
}

/*!
 * Test that bounds the wrong way round, against the contract, give the second,
 * whether the value lies below, between or above them.
 */
TYPED_TEST(ClampOfAnIntegerTest, GivesTheSecondOfBoundsTheWrongWayRound) {
  EXPECT_EQ(utl::Clamp<TypeParam>(1, 9, 2), TypeParam{2});
  EXPECT_EQ(utl::Clamp<TypeParam>(5, 9, 2), TypeParam{2});
  EXPECT_EQ(utl::Clamp<TypeParam>(10, 9, 2), TypeParam{2});
}

/*!
 * Test that the least and the greatest value of the type are clamped, with no
 * overflow on the way.
 */
TYPED_TEST(ClampOfAnIntegerTest, ClampsTheEdgesOfTheType) {
  TypeParam const lowest{std::numeric_limits<TypeParam>::min()};
  TypeParam const highest{std::numeric_limits<TypeParam>::max()};
  auto const above_lowest{static_cast<TypeParam>(lowest + 1)};
  auto const below_highest{static_cast<TypeParam>(highest - 1)};

  EXPECT_EQ(utl::Clamp(lowest, above_lowest, highest), above_lowest);
  EXPECT_EQ(utl::Clamp(highest, lowest, below_highest), below_highest);
}

/*!
 * Test that a value is clamped between a negative and a positive bound, which a
 * comparison of their bits as unsigned would put the other way round.
 */
TEST(ClampTest, ClampsBetweenBoundsOfEitherSign) {
  EXPECT_EQ(utl::Clamp<int8_t>(-8, -4, 4), -4);
  EXPECT_EQ(utl::Clamp<int8_t>(8, -4, 4), 4);
  EXPECT_EQ(utl::Clamp<int8_t>(-3, -4, 4), -3);
}

/*!
 * Test that a type with operator< and no other comparison, all the standard
 * asks of the type, is clamped by that operator.
 */
TEST(ClampTest, ComparesATypeByItsLessOperator) {
  Mark const least{2, 'a'};
  Mark const most{8, 'b'};

  EXPECT_EQ(utl::Clamp(Mark{1, 'c'}, least, most).name, 'a');
  EXPECT_EQ(utl::Clamp(Mark{9, 'c'}, least, most).name, 'b');
}

/*!
 * Test that a value that compares equal to a bound but differs in its name is
 * given itself, not the bound, as std::clamp gives it.
 */
TEST(ClampTest, GivesTheValueWhereItEqualsABound) {
  Mark const least{2, 'a'};
  Mark const most{8, 'b'};

  EXPECT_EQ(utl::Clamp(Mark{2, 'c'}, least, most).name, 'c');
  EXPECT_EQ(utl::Clamp(Mark{8, 'c'}, least, most).name, 'c');
}

/*!
 * Test that the result is a copy, which does not dangle where a bound was a
 * temporary, as a reference would.
 */
TEST(ClampTest, GivesACopyThatCannotDangle) {
  static_assert(
      std::is_same_v<decltype(utl::Clamp(uint8_t{1}, uint8_t{2}, uint8_t{3})),
                     uint8_t>);
}

/*!
 * Test that the compiler computes the value, of a number and of a type whose
 * operator< is constexpr.
 */
TEST(ClampTest, IsComputedByTheCompiler) {
  static_assert(utl::Clamp(uint8_t{1}, uint8_t{2}, uint8_t{9}) == 2);
  static_assert(utl::Clamp(Mark{9, 'c'}, Mark{2, 'a'}, Mark{8, 'b'}).value ==
                8);
}

}  // namespace
}  // namespace utl_test
