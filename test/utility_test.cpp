// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// to_underlying: an enum's value as its underlying type, as C++23's.

#include <gtest/gtest.h>
#include <utl/utility.h>

#include <cstdint>
#include <type_traits>

namespace utl_test {
namespace {

enum class Mode : uint8_t { kOff = 0, kOn = 1, kLast = 255 };
enum class Offset : int8_t { kLeast = -128, kNone = 0, kMost = 127 };
// An enum without a fixed type, which to_underlying() takes as the
// standard's does: T-7 cannot hold for the case under test.
// NOLINTNEXTLINE(performance-enum-size,cppcoreguidelines-use-enum-class): T-7
enum Plain { kPlainFirst = 3 };

// The type of the enum's values, not a wider one.
static_assert(std::is_same_v<decltype(utl::to_underlying(Mode::kOn)), uint8_t>);
static_assert(
    std::is_same_v<decltype(utl::to_underlying(Offset::kNone)), int8_t>);

// The compiler computes it.
static_assert(utl::to_underlying(Mode::kOn) == 1);
static_assert(utl::to_underlying(Offset::kLeast) == -128);

TEST(ToUnderlyingTest, GivesTheValueOfAScopedEnum) {
  Mode const mode{Mode::kOn};

  uint8_t const value{utl::to_underlying(mode)};

  EXPECT_EQ(value, 1);
}

TEST(ToUnderlyingTest, GivesTheLeastAndTheGreatestValue) {
  EXPECT_EQ(utl::to_underlying(Mode::kOff), 0);
  EXPECT_EQ(utl::to_underlying(Mode::kLast), 255);
}

TEST(ToUnderlyingTest, KeepsTheSignOfASignedType) {
  EXPECT_EQ(utl::to_underlying(Offset::kLeast), -128);
  EXPECT_EQ(utl::to_underlying(Offset::kMost), 127);
}

TEST(ToUnderlyingTest, GivesAValueTheEnumDoesNotName) {
  auto const unnamed{static_cast<Mode>(42)};

  EXPECT_EQ(utl::to_underlying(unnamed), 42);
}

TEST(ToUnderlyingTest, TakesAnEnumWithoutAFixedType) {
  EXPECT_EQ(utl::to_underlying(kPlainFirst), 3);
}

}  // namespace
}  // namespace utl_test
