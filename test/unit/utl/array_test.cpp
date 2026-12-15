// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// array, make_array() and make_array<T>().

#include <gtest/gtest.h>
#include <utl/array.h>
#include <utl/index_error.h>

#include <cstdint>
#include <type_traits>

namespace utl_test {
namespace {

using utl::array;

TEST(ArrayTest, SizeAndElements) {
  array<int, 3> rows{{1, 2, 3}};
  EXPECT_EQ(rows.size(), 3u);
  EXPECT_EQ(rows.max_size(), 3u);
  EXPECT_FALSE(rows.empty());
  EXPECT_EQ(rows[1], 2);
  EXPECT_EQ(rows.front(), 1);
  EXPECT_EQ(rows.back(), 3);
  EXPECT_EQ(rows.data(), &rows.front());
  rows.front() = 4;
  rows.back() = 6;
  rows[1] = 5;
  array<int, 3> const& same{rows};
  EXPECT_EQ(same.front() + same[1] + same.back(), 15);
  EXPECT_EQ(same.data(), rows.data());
}

TEST(ArrayTest, Iterates) {
  array<int, 3> rows{{1, 2, 3}};
  int sum{0};
  for (int& row : rows) {
    row *= 2;
  }
  for (int const row : static_cast<array<int, 3> const&>(rows)) {
    sum += row;
  }
  EXPECT_EQ(sum, 12);
  EXPECT_EQ(rows.cend() - rows.cbegin(), 3);
}

TEST(ArrayTest, AtReturnsAResult) {
  array<int, 3> const rows{{1, 2, 3}};
  EXPECT_EQ(rows.at(2).ValueOr(0), 3);
  EXPECT_EQ(rows.at(3).status(), utl::IndexError::kOutOfRange);
}

TEST(ArrayTest, CopiesComparesAndFills) {
  array<int, 3> const rows{{1, 2, 3}};
  array<int, 3> copy{rows};
  EXPECT_EQ(copy, rows);
  copy.fill(5);
  EXPECT_NE(copy, rows);
  EXPECT_EQ(copy[0] + copy[2], 10);
}

constexpr array<uint8_t, 0> kNone{};
constexpr array<uint8_t, 0> kAlsoNone{};
// NOLINTNEXTLINE(readability-container-size-empty): size() is tested
static_assert(kNone.size() == 0, "an array of none has size 0");
static_assert(kNone.max_size() == 0, "and can hold no more");
static_assert(kNone.empty(), "and is empty");
static_assert(kNone.data() == nullptr, "with no element to point to");
static_assert(kNone.begin() == kNone.end(), "nor any to iterate");
static_assert(kNone.cbegin() == kNone.cend(), "for reading either");
static_assert(kNone == kAlsoNone, "it equals another of none");
static_assert(!(kNone != kAlsoNone), "and never differs from one");

TEST(ArrayTest, HoldsNoElementsAtSizeZero) {
  array<int, 0> none{};

  EXPECT_EQ(none.size(), 0u);
  EXPECT_TRUE(none.empty());
  EXPECT_EQ(none.data(), nullptr);
  EXPECT_EQ(none.at(0).status(), utl::IndexError::kOutOfRange);
}

TEST(ArrayTest, NeverIteratesOverNoElements) {
  array<int, 0> none{};
  int count{0};

  for (int const element : none) {
    static_cast<void>(element);
    ++count;
  }

  for (int const element : static_cast<array<int, 0> const&>(none)) {
    static_cast<void>(element);
    ++count;
  }

  EXPECT_EQ(count, 0);
  EXPECT_EQ(none.begin(), none.end());
}

TEST(ArrayTest, FillsNoElementsAndEqualsAnother) {
  array<int, 0> none{};
  array<int, 0> const other{};

  none.fill(5);

  EXPECT_EQ(none, other);
  EXPECT_FALSE(none != other);
}

TEST(ArrayTest, TakesBracesOfNoValuesAsOneOfNTakesValues) {
  array<uint8_t, 0> const braced{{}};
  constexpr auto kMade{utl::make_array<uint8_t>()};

  static_assert(std::is_same_v<decltype(kMade), array<uint8_t, 0> const>);
  EXPECT_TRUE(braced.empty());
  EXPECT_TRUE(kMade.empty());
}

TEST(ArrayTest, MakeArrayTakesTypeAndSize) {
  constexpr auto kMade{utl::make_array(uint8_t{1}, uint8_t{2})};
  static_assert(sizeof(kMade) == 2, "two uint8_t");
  EXPECT_EQ(kMade.size(), 2u);
  EXPECT_EQ(kMade[1], 2);
}

TEST(ArrayTest, MakeArrayOfATypeTakesTheSizeFromTheValues) {
  constexpr auto kFont{utl::make_array<uint8_t>('F', 0, 32, 255)};
  static_assert(sizeof(kFont) == 4, "four uint8_t");
  static_assert(kFont[3] == 255, "made when compiling");
  EXPECT_EQ(kFont.size(), 4u);
  EXPECT_EQ(kFont[0], 'F');
  EXPECT_EQ(kFont[1], 0);
  EXPECT_EQ(kFont[2], 32);
  EXPECT_EQ(kFont[3], 255);
}

TEST(ArrayTest, MakeArrayOfATypeTakesNegativeValuesThatFit) {
  constexpr auto kOffsets{utl::make_array<int8_t>(-128, 0, 127)};
  static_assert(sizeof(kOffsets) == 3, "three int8_t");
  EXPECT_EQ(kOffsets[0], -128);
  EXPECT_EQ(kOffsets[1], 0);
  EXPECT_EQ(kOffsets[2], 127);
}

TEST(ArrayTest, MakeArrayOfATypeTakesElementsOfTheTypeAsTheyAre) {
  static constexpr char kFirst[] = "first";
  static constexpr char kSecond[] = "second";
  constexpr auto kTexts{utl::make_array<char const*>(kFirst, kSecond)};
  EXPECT_EQ(kTexts.size(), 2u);
  EXPECT_EQ(kTexts[0], kFirst);
  EXPECT_EQ(kTexts[1], kSecond);
}

TEST(ArrayTest, MakeArrayOfATypeTakesValuesOfTheType) {
  constexpr auto kMade{utl::make_array<uint8_t>(uint8_t{1}, uint8_t{2})};
  static_assert(sizeof(kMade) == 2, "two uint8_t");
  EXPECT_EQ(kMade[0], 1);
  EXPECT_EQ(kMade[1], 2);
}

// Texts that may be written, into an array that only reads them: the range
// check cast each pointer back to char*, which does not compile.
TEST(ArrayTest, MakeArrayOfATypeTakesWhatConvertsWithoutNarrowing) {
  char first[] = "first";
  char second[] = "second";
  auto const texts{utl::make_array<char const*>(first, second)};
  EXPECT_EQ(texts[0], first);
  EXPECT_EQ(texts[1], second);
}

// An aggregate of the type, which the range check cannot compare.
TEST(ArrayTest, MakeArrayOfATypeTakesAnAggregateOfTheType) {
  struct Point {
    int8_t x;
    int8_t y;
  };
  constexpr auto kCorners{utl::make_array<Point>(Point{1, 2}, Point{3, 4})};
  EXPECT_EQ(kCorners[0].x + kCorners[1].y, 5);
}

TEST(ArrayTest, GivesAnElementOfATemporaryAsACopy) {
  static_assert(std::is_same_v<decltype(array<int, 3>{{1, 2, 3}}[0]), int>);
  static_assert(
      std::is_same_v<decltype(array<int, 3>{{1, 2, 3}}.front()), int>);
  static_assert(std::is_same_v<decltype(array<int, 3>{{1, 2, 3}}.back()), int>);
  static_assert(std::is_same_v<decltype(array<int const, 2>{{1, 2}}[0]), int>);

  EXPECT_EQ((array<int, 3>{{1, 2, 3}}[1]), 2);
  EXPECT_EQ((array<int, 3>{{1, 2, 3}}.front()), 1);
  EXPECT_EQ((array<int, 3>{{1, 2, 3}}.back()), 3);
}

}  // namespace
}  // namespace utl_test
