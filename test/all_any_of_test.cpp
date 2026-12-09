// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// all_of and any_of: whether every element of a range, or one of them, has a
// property, as the standard's.

#include <avr/pgmspace.h>
#include <gtest/gtest.h>
#include <utl/all_any_of.h>
#include <utl/array.h>
#include <utl/flash_span.h>

#include <cstdint>

namespace utl_test {
namespace {

constexpr bool IsEven(uint8_t value) { return (value % 2u) == 0u; }

// A function object, which the standard takes as a predicate as well.
struct IsGreaterThan {
  uint8_t limit;

  constexpr bool operator()(uint8_t value) const { return value > limit; }
};

// A result that converts to bool only explicitly, as utl::optional does.
struct Answer {
  bool value;

  explicit operator bool() const { return value; }
};

Answer AnswerIsEven(uint8_t value) { return Answer{IsEven(value)}; }

// IsEven, counting its calls into `calls`, to show where a search stops.
auto CountingIsEven(uint8_t& calls) {
  return [&calls](uint8_t value) {
    ++calls;
    return IsEven(value);
  };
}

constexpr utl::array<uint8_t, 4> kEven{{2, 4, 6, 8}};
constexpr utl::array<uint8_t, 4> kOneOdd{{2, 4, 5, 8}};
constexpr utl::array<uint8_t, 4> kOdd{{1, 3, 5, 7}};
constexpr utl::array<uint8_t, 4> kLastEven{{1, 3, 5, 8}};
constexpr utl::array<uint8_t, 4> kLastOdd{{2, 4, 6, 7}};
// NOLINTNEXTLINE(modernize-avoid-c-arrays): a table in flash, as a sketch has
constexpr uint8_t kFlashEven[] PROGMEM{2, 4, 6, 8};

TEST(AnyOfTest, FindsAnElementThatHasTheProperty) {
  EXPECT_TRUE(utl::any_of(kOneOdd.begin(), kOneOdd.end(), IsEven));
}

TEST(AnyOfTest, FindsTheLastElementAlone) {
  EXPECT_TRUE(utl::any_of(kLastEven.begin(), kLastEven.end(), IsEven));
}

TEST(AnyOfTest, FindsNoneWhereNoElementHasIt) {
  EXPECT_FALSE(utl::any_of(kOdd.begin(), kOdd.end(), IsEven));
}

TEST(AnyOfTest, FindsNoneInAnEmptyRange) {
  EXPECT_FALSE(utl::any_of(kEven.begin(), kEven.begin(), IsEven));
}

TEST(AnyOfTest, StopsAtTheFirstElementThatHasIt) {
  uint8_t calls{0};

  bool const found{
      utl::any_of(kEven.begin(), kEven.end(), CountingIsEven(calls))};

  EXPECT_TRUE(found);
  EXPECT_EQ(calls, 1);
}

TEST(AnyOfTest, CallsThePredicateOncePerElementWhereNoneHasIt) {
  uint8_t calls{0};

  bool const found{
      utl::any_of(kOdd.begin(), kOdd.end(), CountingIsEven(calls))};

  EXPECT_FALSE(found);
  EXPECT_EQ(calls, 4);
}

TEST(AnyOfTest, TakesALambda) {
  auto const is_five{[](uint8_t value) { return value == 5u; }};

  EXPECT_TRUE(utl::any_of(kOneOdd.begin(), kOneOdd.end(), is_five));
  EXPECT_FALSE(utl::any_of(kEven.begin(), kEven.end(), is_five));
}

TEST(AnyOfTest, TakesAFunctionObject) {
  EXPECT_TRUE(utl::any_of(kOneOdd.begin(), kOneOdd.end(), IsGreaterThan{6}));
}

TEST(AnyOfTest, TakesAResultThatConvertsExplicitly) {
  EXPECT_TRUE(utl::any_of(kLastEven.begin(), kLastEven.end(), AnswerIsEven));
  EXPECT_FALSE(utl::any_of(kOdd.begin(), kOdd.end(), AnswerIsEven));
}

TEST(AnyOfTest, TakesACArray) {
  // NOLINTNEXTLINE(modernize-avoid-c-arrays): what a sketch has
  uint8_t const values[]{3, 9, 12};

  EXPECT_TRUE(utl::any_of(values, values + 3, IsEven));
}

TEST(AnyOfTest, TakesTheIteratorsOfAFlashSpan) {
  utl::flash_span<uint8_t> const table{kFlashEven};

  EXPECT_TRUE(utl::any_of(table.begin(), table.end(), IsGreaterThan{7}));
}

TEST(AnyOfTest, IsComputedByTheCompiler) {
  static_assert(utl::any_of(kOneOdd.begin(), kOneOdd.end(), IsEven));
  static_assert(!utl::any_of(kOdd.begin(), kOdd.end(), IsEven));
}

TEST(AllOfTest, FindsThatEveryElementHasTheProperty) {
  EXPECT_TRUE(utl::all_of(kEven.begin(), kEven.end(), IsEven));
}

TEST(AllOfTest, FindsAnElementThatLacksIt) {
  EXPECT_FALSE(utl::all_of(kOneOdd.begin(), kOneOdd.end(), IsEven));
}

TEST(AllOfTest, FindsTheLastElementAloneThatLacksIt) {
  EXPECT_FALSE(utl::all_of(kLastOdd.begin(), kLastOdd.end(), IsEven));
}

TEST(AllOfTest, HoldsForAnEmptyRange) {
  EXPECT_TRUE(utl::all_of(kOdd.begin(), kOdd.begin(), IsEven));
}

TEST(AllOfTest, StopsAtTheFirstElementThatLacksIt) {
  uint8_t calls{0};

  bool const holds{
      utl::all_of(kOdd.begin(), kOdd.end(), CountingIsEven(calls))};

  EXPECT_FALSE(holds);
  EXPECT_EQ(calls, 1);
}

TEST(AllOfTest, CallsThePredicateOncePerElementWhereEveryOneHasIt) {
  uint8_t calls{0};

  bool const holds{
      utl::all_of(kEven.begin(), kEven.end(), CountingIsEven(calls))};

  EXPECT_TRUE(holds);
  EXPECT_EQ(calls, 4);
}

TEST(AllOfTest, TakesAFunctionObject) {
  EXPECT_TRUE(utl::all_of(kEven.begin(), kEven.end(), IsGreaterThan{1}));
}

TEST(AllOfTest, TakesAResultThatConvertsExplicitly) {
  EXPECT_FALSE(utl::all_of(kLastOdd.begin(), kLastOdd.end(), AnswerIsEven));
  EXPECT_TRUE(utl::all_of(kEven.begin(), kEven.end(), AnswerIsEven));
}

TEST(AllOfTest, TakesTheIteratorsOfAFlashSpan) {
  utl::flash_span<uint8_t> const table{kFlashEven};

  EXPECT_TRUE(utl::all_of(table.begin(), table.end(), IsGreaterThan{1}));
}

TEST(AllOfTest, IsComputedByTheCompiler) {
  static_assert(utl::all_of(kEven.begin(), kEven.end(), IsEven));
  static_assert(!utl::all_of(kOneOdd.begin(), kOneOdd.end(), IsEven));
}

}  // namespace
}  // namespace utl_test
