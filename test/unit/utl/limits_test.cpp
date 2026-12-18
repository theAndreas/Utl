// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * numeric_limits: the limits of the arithmetic types, as the standard's. On
 * the host the standard's are there to compare with; SelfCheck sees those of
 * the AVR, where an int is 16 bits and a double a float.
 */

#include <gtest/gtest.h>
#include <utl/limits.h>

#include <cstdint>
#include <limits>

#include "test/support/fixtures/unit/utl/limits_fixture.h"

namespace utl_test {
namespace {

TYPED_TEST_SUITE(LimitsTest, Types);

/*!
 * Test that the numbers of every arithmetic type are the standard's, the
 * named types tested beside the fixed-width ones, as which of them is an alias
 * of which differs on each target.
 */
TYPED_TEST(LimitsTest, AreTheStandardsNumbers) {
  using Ours = utl::numeric_limits<TypeParam>;
  using Theirs = std::numeric_limits<TypeParam>;

  EXPECT_EQ(Ours::is_signed, Theirs::is_signed);
  EXPECT_EQ(Ours::is_integer, Theirs::is_integer);
  EXPECT_EQ(Ours::digits, Theirs::digits);
  EXPECT_EQ(Ours::digits10, Theirs::digits10);
}

/*!
 * Test that the least, the greatest and the lowest value of every arithmetic
 * type are the standard's, where the least of a floating-point type is the
 * smallest above 0.
 */
TYPED_TEST(LimitsTest, AreTheStandardsValues) {
  using Ours = utl::numeric_limits<TypeParam>;
  using Theirs = std::numeric_limits<TypeParam>;

  EXPECT_EQ(Ours::Min(), Theirs::min());
  EXPECT_EQ(Ours::Max(), Theirs::max());
  EXPECT_EQ(Ours::Lowest(), Theirs::lowest());
}

/*!
 * Test that the limits of a const, a volatile and a const volatile type are
 * those of the type without them, as the standard gives them.
 */
TEST(LimitsTest, OfAConstOrVolatileTypeAreThoseOfTheType) {
  EXPECT_EQ(utl::numeric_limits<uint8_t const>::Max(), 255);
  EXPECT_EQ(utl::numeric_limits<int8_t volatile>::Min(), -128);
  EXPECT_EQ(utl::numeric_limits<float const volatile>::Max(),
            std::numeric_limits<float>::max());
}

/*!
 * Test that the compiler computes the values and properties of an integer,
 * as a sketch needs them for the size of an array.
 */
TEST(LimitsTest, OfAnIntegerAreConstantExpressions) {
  static_assert(utl::numeric_limits<uint16_t>::Max() == 65535, "a constant");
  static_assert(utl::numeric_limits<int16_t>::Min() == -32768, "a constant");
  static_assert(utl::numeric_limits<int16_t>::Lowest() == -32768, "a constant");
  static_assert(utl::numeric_limits<uint16_t>::digits == 16, "a constant");
  static_assert(utl::numeric_limits<uint64_t>::digits10 == 19, "a constant");
  static_assert(utl::numeric_limits<int8_t>::is_signed, "a constant");
  static_assert(utl::numeric_limits<int8_t>::is_integer, "a constant");
}

/*!
 * Test that the compiler computes the limits of float and double, whose least
 * value lies above 0 and whose lowest is the greatest negated.
 */
TEST(LimitsTest, OfAFloatAreConstantExpressions) {
  static_assert(utl::numeric_limits<float>::Min() > 0.0F, "a constant");
  static_assert(utl::numeric_limits<float>::Lowest() ==
                    -utl::numeric_limits<float>::Max(),
                "a constant");
  static_assert(utl::numeric_limits<double>::Min() > 0.0, "a constant");
  static_assert(utl::numeric_limits<double>::Lowest() ==
                    -utl::numeric_limits<double>::Max(),
                "a constant");
  static_assert(!utl::numeric_limits<double>::is_integer, "a constant");
}

}  // namespace
}  // namespace utl_test
