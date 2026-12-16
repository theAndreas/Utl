// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Min and Max: the lesser and the greater of two values, as std::min and
// std::max.

#include <gtest/gtest.h>
#include <utl/min_max.h>

#include <cstdint>
#include <type_traits>

#include "test/support/fixtures/unit/utl/min_max_fixture.h"

namespace utl_test {
namespace {

/*!
 * Test that the result is a copy, which does not dangle where an argument was
 * a temporary, as a reference would.
 */
TEST(MinTest, GivesACopyThatCannotDangle) {
  static_assert(
      std::is_same_v<decltype(utl::Min(uint8_t{1}, uint8_t{2})), uint8_t>);
}

/*!
 * Test that the lesser value is given as the first argument and as the
 * second, so that its place does not decide.
 */
TEST(MinTest, GivesTheLesserValue) {
  uint8_t const lesser{3};
  uint8_t const greater{7};

  EXPECT_EQ(utl::Min(lesser, greater), 3);
  EXPECT_EQ(utl::Min(greater, lesser), 3);
}

/*!
 * Test that the edges of a signed type, -128 and 127, which a comparison of
 * their bits as unsigned would put the other way round, compare as signed.
 */
TEST(MinTest, ComparesSignedValues) {
  int8_t const negative{-128};
  int8_t const positive{127};

  EXPECT_EQ(utl::Min(positive, negative), -128);
  EXPECT_EQ(utl::Min(negative, positive), -128);
}

/*!
 * Test that a type with operator< and no other comparison, all the standard
 * asks of the type, is compared by that operator.
 */
TEST(MinTest, ComparesATypeByItsLessOperator) {
  Rank const low{2, 'a'};
  Rank const high{8, 'b'};

  EXPECT_EQ(utl::Min(low, high).name, 'a');
  EXPECT_EQ(utl::Min(high, low).name, 'a');
}

/*!
 * Test that of two values that compare equal but differ in their name, the
 * first is given, as std::min gives it.
 */
TEST(MinTest, GivesTheFirstOfTwoEqualValues) {
  Rank const first{5, 'a'};
  Rank const second{5, 'b'};

  Rank const lesser{utl::Min(first, second)};

  EXPECT_EQ(lesser.name, 'a');
}

/*!
 * Test that the compiler computes the value, of a number and of a type whose
 * operator< is constexpr.
 */
TEST(MinTest, IsComputedByTheCompiler) {
  static_assert(utl::Min(uint8_t{3}, uint8_t{7}) == 3);
  static_assert(utl::Min(Rank{9, 'a'}, Rank{4, 'b'}).value == 4);
}

/*!
 * Test that the result is a copy, which does not dangle where an argument was
 * a temporary, as a reference would.
 */
TEST(MaxTest, GivesACopyThatCannotDangle) {
  static_assert(
      std::is_same_v<decltype(utl::Max(uint8_t{1}, uint8_t{2})), uint8_t>);
}

/*!
 * Test that the greater value is given as the first argument and as the
 * second, so that its place does not decide.
 */
TEST(MaxTest, GivesTheGreaterValue) {
  uint8_t const lesser{3};
  uint8_t const greater{7};

  EXPECT_EQ(utl::Max(lesser, greater), 7);
  EXPECT_EQ(utl::Max(greater, lesser), 7);
}

/*!
 * Test that the edges of a signed type, -128 and 127, which a comparison of
 * their bits as unsigned would put the other way round, compare as signed.
 */
TEST(MaxTest, ComparesSignedValues) {
  int8_t const negative{-128};
  int8_t const positive{127};

  EXPECT_EQ(utl::Max(negative, positive), 127);
  EXPECT_EQ(utl::Max(positive, negative), 127);
}

/*!
 * Test that a type with operator< and no other comparison, all the standard
 * asks of the type, is compared by that operator.
 */
TEST(MaxTest, ComparesATypeByItsLessOperator) {
  Rank const low{2, 'a'};
  Rank const high{8, 'b'};

  EXPECT_EQ(utl::Max(low, high).name, 'b');
  EXPECT_EQ(utl::Max(high, low).name, 'b');
}

/*!
 * Test that of two values that compare equal but differ in their name, the
 * first is given, as std::max gives it.
 */
TEST(MaxTest, GivesTheFirstOfTwoEqualValues) {
  Rank const first{5, 'a'};
  Rank const second{5, 'b'};

  Rank const greater{utl::Max(first, second)};

  EXPECT_EQ(greater.name, 'a');
}

/*!
 * Test that the compiler computes the value, of a number and of a type whose
 * operator< is constexpr.
 */
TEST(MaxTest, IsComputedByTheCompiler) {
  static_assert(utl::Max(uint8_t{3}, uint8_t{7}) == 7);
  static_assert(utl::Max(Rank{9, 'a'}, Rank{4, 'b'}).value == 9);
}

}  // namespace
}  // namespace utl_test
