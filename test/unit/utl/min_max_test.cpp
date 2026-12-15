// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Min and Max: the lesser and the greater of two values, as std::min and
// std::max.

#include <gtest/gtest.h>
#include <utl/min_max.h>

#include <cstdint>
#include <type_traits>

namespace utl_test {
namespace {

// A type that compares by operator< alone, as the standard asks of T, with a
// name that the comparison leaves out, so that two equal ranks can be told
// apart.
struct Rank {
  uint8_t value;
  char name;

  friend constexpr bool operator<(Rank const& lhs, Rank const& rhs) {
    return lhs.value < rhs.value;
  }
};

// A copy, which does not dangle where an argument was a temporary.
static_assert(
    std::is_same_v<decltype(utl::Min(uint8_t{1}, uint8_t{2})), uint8_t>);
static_assert(
    std::is_same_v<decltype(utl::Max(uint8_t{1}, uint8_t{2})), uint8_t>);

TEST(MinTest, GivesTheLesserValue) {
  uint8_t const lesser{3};
  uint8_t const greater{7};

  EXPECT_EQ(utl::Min(lesser, greater), 3);
  EXPECT_EQ(utl::Min(greater, lesser), 3);
}

TEST(MinTest, ComparesSignedValues) {
  int8_t const negative{-128};
  int8_t const positive{127};

  EXPECT_EQ(utl::Min(positive, negative), -128);
  EXPECT_EQ(utl::Min(negative, positive), -128);
}

TEST(MinTest, ComparesATypeByItsLessOperator) {
  Rank const low{2, 'a'};
  Rank const high{8, 'b'};

  EXPECT_EQ(utl::Min(low, high).name, 'a');
  EXPECT_EQ(utl::Min(high, low).name, 'a');
}

TEST(MinTest, GivesTheFirstOfTwoEqualValues) {
  Rank const first{5, 'a'};
  Rank const second{5, 'b'};

  Rank const lesser{utl::Min(first, second)};

  EXPECT_EQ(lesser.name, 'a');
}

TEST(MinTest, IsComputedByTheCompiler) {
  static_assert(utl::Min(uint8_t{3}, uint8_t{7}) == 3);
  static_assert(utl::Min(Rank{9, 'a'}, Rank{4, 'b'}).value == 4);
}

TEST(MaxTest, GivesTheGreaterValue) {
  uint8_t const lesser{3};
  uint8_t const greater{7};

  EXPECT_EQ(utl::Max(lesser, greater), 7);
  EXPECT_EQ(utl::Max(greater, lesser), 7);
}

TEST(MaxTest, ComparesSignedValues) {
  int8_t const negative{-128};
  int8_t const positive{127};

  EXPECT_EQ(utl::Max(negative, positive), 127);
  EXPECT_EQ(utl::Max(positive, negative), 127);
}

TEST(MaxTest, ComparesATypeByItsLessOperator) {
  Rank const low{2, 'a'};
  Rank const high{8, 'b'};

  EXPECT_EQ(utl::Max(low, high).name, 'b');
  EXPECT_EQ(utl::Max(high, low).name, 'b');
}

TEST(MaxTest, GivesTheFirstOfTwoEqualValues) {
  Rank const first{5, 'a'};
  Rank const second{5, 'b'};

  Rank const greater{utl::Max(first, second)};

  EXPECT_EQ(greater.name, 'a');
}

TEST(MaxTest, IsComputedByTheCompiler) {
  static_assert(utl::Max(uint8_t{3}, uint8_t{7}) == 7);
  static_assert(utl::Max(Rank{9, 'a'}, Rank{4, 'b'}).value == 9);
}

}  // namespace
}  // namespace utl_test
