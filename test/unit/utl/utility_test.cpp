// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// to_underlying: an enum's value as its underlying type, as C++23's.

#include <gtest/gtest.h>
#include <utl/utility.h>

#include <cstdint>
#include <type_traits>

#include "test/support/fixtures/unit/utl/utility_fixture.h"

namespace utl_test {
namespace {

/*!
 * Test that the value of an unsigned and of a signed enum comes in the type
 * the enum fixes, not in a wider one.
 */
TEST(ToUnderlyingTest, GivesTheTypeOfTheEnumsValues) {
  static_assert(
      std::is_same_v<decltype(utl::to_underlying(Mode::kOn)), uint8_t>);
  static_assert(
      std::is_same_v<decltype(utl::to_underlying(Offset::kNone)), int8_t>);
}

/*!
 * Test that the compiler computes the value, of an unsigned and of a signed
 * enum.
 */
TEST(ToUnderlyingTest, IsComputedByTheCompiler) {
  static_assert(utl::to_underlying(Mode::kOn) == 1);
  static_assert(utl::to_underlying(Offset::kLeast) == -128);
}

/*!
 * Test that a scoped enum, the case the function is for, as it converts to no
 * number without a cast, gives its value.
 */
TEST(ToUnderlyingTest, GivesTheValueOfAScopedEnum) {
  Mode const mode{Mode::kOn};

  uint8_t const value{utl::to_underlying(mode)};

  EXPECT_EQ(value, 1);
}

/*!
 * Test that the edges of an unsigned type, 0 and 255, come out as they are.
 */
TEST(ToUnderlyingTest, GivesTheLeastAndTheGreatestValue) {
  EXPECT_EQ(utl::to_underlying(Mode::kOff), 0);
  EXPECT_EQ(utl::to_underlying(Mode::kLast), 255);
}

/*!
 * Test that the edges of a signed type, -128 and 127, keep their sign, which a
 * conversion to an unsigned type would lose.
 */
TEST(ToUnderlyingTest, KeepsTheSignOfASignedType) {
  EXPECT_EQ(utl::to_underlying(Offset::kLeast), -128);
  EXPECT_EQ(utl::to_underlying(Offset::kMost), 127);
}

/*!
 * Test that a value no enumerator names, which an enum with a fixed type holds
 * all the same, comes out as it is.
 */
TEST(ToUnderlyingTest, GivesAValueTheEnumDoesNotName) {
  auto const unnamed{static_cast<Mode>(42)};

  EXPECT_EQ(utl::to_underlying(unnamed), 42);
}

/*!
 * Test that a plain enum, whose underlying type the compiler chooses, gives
 * its value.
 */
TEST(ToUnderlyingTest, TakesAnEnumWithoutAFixedType) {
  // An enum without a fixed type, which to_underlying() takes as the
  // standard's does: T-7 cannot hold for the case under test.
  // NOLINTNEXTLINE(performance-enum-size,cppcoreguidelines-use-enum-class): T-7
  enum Plain { kPlainFirst = 3 };

  EXPECT_EQ(utl::to_underlying(kPlainFirst), 3);
}

}  // namespace
}  // namespace utl_test
