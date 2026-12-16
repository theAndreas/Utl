// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// all_of and any_of: whether every element of a range, or one of them, has a
// property, as the standard's.

#include <gtest/gtest.h>
#include <utl/all_any_of.h>
#include <utl/flash_span.h>

#include <cstdint>

#include "test/support/fixtures/unit/utl/all_any_of_fixture.h"

namespace utl_test {
namespace {

/*!
 * Test that any_of finds an even element in a range where most elements
 * are even, the first among them.
 */
TEST(AnyOfTest, FindsAnElementThatHasTheProperty) {
  EXPECT_TRUE(utl::any_of(kOneOdd.begin(), kOneOdd.end(), IsEven));
}

/*!
 * Test that any_of finds an even element in a range where only the last
 * element is even, which the search reaches only by going through all the
 * others.
 */
TEST(AnyOfTest, FindsTheLastElementAlone) {
  EXPECT_TRUE(utl::any_of(kLastEven.begin(), kLastEven.end(), IsEven));
}

/*!
 * Test that any_of finds no even element in a range of odd values alone,
 * where the search runs to its end.
 */
TEST(AnyOfTest, FindsNoneWhereNoElementHasIt) {
  EXPECT_FALSE(utl::any_of(kOdd.begin(), kOdd.end(), IsEven));
}

/*!
 * Test that any_of finds none in a range of even values whose begin is its
 * end, as no element is in it.
 */
TEST(AnyOfTest, FindsNoneInAnEmptyRange) {
  EXPECT_FALSE(utl::any_of(kEven.begin(), kEven.begin(), IsEven));
}

/*!
 * Test that any_of asks the predicate once on a range of even values alone,
 * as the first gives the answer.
 */
TEST(AnyOfTest, StopsAtTheFirstElementThatHasIt) {
  uint8_t calls{0};

  bool const found{
      utl::any_of(kEven.begin(), kEven.end(), CountingIsEven(calls))};

  EXPECT_TRUE(found);
  EXPECT_EQ(calls, 1);
}

/*!
 * Test that any_of asks the predicate of each element of a range of odd
 * values alone, and of none twice.
 */
TEST(AnyOfTest, CallsThePredicateOncePerElementWhereNoneHasIt) {
  uint8_t calls{0};

  bool const found{
      utl::any_of(kOdd.begin(), kOdd.end(), CountingIsEven(calls))};

  EXPECT_FALSE(found);
  EXPECT_EQ(calls, 4);
}

/*!
 * Test that any_of takes a lambda, the predicate a sketch writes most, on a
 * range that holds its value and on one that does not.
 */
TEST(AnyOfTest, TakesALambda) {
  auto const is_five{[](uint8_t value) { return value == 5u; }};

  EXPECT_TRUE(utl::any_of(kOneOdd.begin(), kOneOdd.end(), is_five));
  EXPECT_FALSE(utl::any_of(kEven.begin(), kEven.end(), is_five));
}

/*!
 * Test that any_of takes a function object as the predicate, which carries
 * a limit of its own in a member.
 */
TEST(AnyOfTest, TakesAFunctionObject) {
  EXPECT_TRUE(utl::any_of(kOneOdd.begin(), kOneOdd.end(), IsGreaterThan{6}));
}

/*!
 * Test that any_of takes a predicate whose result converts to bool only
 * explicitly, which an implicit conversion inside the search would refuse.
 */
TEST(AnyOfTest, TakesAResultThatConvertsExplicitly) {
  EXPECT_TRUE(utl::any_of(kLastEven.begin(), kLastEven.end(), AnswerIsEven));
  EXPECT_FALSE(utl::any_of(kOdd.begin(), kOdd.end(), AnswerIsEven));
}

/*!
 * Test that any_of takes pointers into a C array as the iterators, as a
 * sketch has them.
 */
TEST(AnyOfTest, TakesACArray) {
  // NOLINTNEXTLINE(modernize-avoid-c-arrays): what a sketch has
  uint8_t const values[]{3, 9, 12};

  EXPECT_TRUE(utl::any_of(values, values + 3, IsEven));
}

/*!
 * Test that any_of takes iterators that are no pointers, the ones of a
 * flash_span, whose * reads each element from flash.
 */
TEST(AnyOfTest, TakesTheIteratorsOfAFlashSpan) {
  utl::flash_span<uint8_t> const table{kFlashEven};

  EXPECT_TRUE(utl::any_of(table.begin(), table.end(), IsGreaterThan{7}));
}

/*!
 * Test that the compiler computes the answer of any_of, on a range with an
 * even value and on one without.
 */
TEST(AnyOfTest, IsComputedByTheCompiler) {
  static_assert(utl::any_of(kOneOdd.begin(), kOneOdd.end(), IsEven));
  static_assert(!utl::any_of(kOdd.begin(), kOdd.end(), IsEven));
}

/*!
 * Test that all_of finds the property in every element of a range of even
 * values alone, which the search goes through to its end.
 */
TEST(AllOfTest, FindsThatEveryElementHasTheProperty) {
  EXPECT_TRUE(utl::all_of(kEven.begin(), kEven.end(), IsEven));
}

/*!
 * Test that all_of finds the one odd value in a range of even ones.
 */
TEST(AllOfTest, FindsAnElementThatLacksIt) {
  EXPECT_FALSE(utl::all_of(kOneOdd.begin(), kOneOdd.end(), IsEven));
}

/*!
 * Test that all_of finds the odd element of a range where only the last
 * element is odd, which the search reaches only by going through all the
 * others.
 */
TEST(AllOfTest, FindsTheLastElementAloneThatLacksIt) {
  EXPECT_FALSE(utl::all_of(kLastOdd.begin(), kLastOdd.end(), IsEven));
}

/*!
 * Test that all_of holds for a range of odd values whose begin is its end,
 * as no element in it lacks the property.
 */
TEST(AllOfTest, HoldsForAnEmptyRange) {
  EXPECT_TRUE(utl::all_of(kOdd.begin(), kOdd.begin(), IsEven));
}

/*!
 * Test that all_of asks the predicate once on a range of odd values alone,
 * as the first gives the answer.
 */
TEST(AllOfTest, StopsAtTheFirstElementThatLacksIt) {
  uint8_t calls{0};

  bool const holds{
      utl::all_of(kOdd.begin(), kOdd.end(), CountingIsEven(calls))};

  EXPECT_FALSE(holds);
  EXPECT_EQ(calls, 1);
}

/*!
 * Test that all_of asks the predicate of each element of a range of even
 * values alone, and of none twice.
 */
TEST(AllOfTest, CallsThePredicateOncePerElementWhereEveryOneHasIt) {
  uint8_t calls{0};

  bool const holds{
      utl::all_of(kEven.begin(), kEven.end(), CountingIsEven(calls))};

  EXPECT_TRUE(holds);
  EXPECT_EQ(calls, 4);
}

/*!
 * Test that all_of takes a function object as the predicate, which carries
 * a limit of its own in a member.
 */
TEST(AllOfTest, TakesAFunctionObject) {
  EXPECT_TRUE(utl::all_of(kEven.begin(), kEven.end(), IsGreaterThan{1}));
}

/*!
 * Test that all_of takes a predicate whose result converts to bool only
 * explicitly, which an implicit conversion inside the search would refuse.
 */
TEST(AllOfTest, TakesAResultThatConvertsExplicitly) {
  EXPECT_FALSE(utl::all_of(kLastOdd.begin(), kLastOdd.end(), AnswerIsEven));
  EXPECT_TRUE(utl::all_of(kEven.begin(), kEven.end(), AnswerIsEven));
}

/*!
 * Test that all_of takes iterators that are no pointers, the ones of a
 * flash_span, whose * reads each element from flash.
 */
TEST(AllOfTest, TakesTheIteratorsOfAFlashSpan) {
  utl::flash_span<uint8_t> const table{kFlashEven};

  EXPECT_TRUE(utl::all_of(table.begin(), table.end(), IsGreaterThan{1}));
}

/*!
 * Test that the compiler computes the answer of all_of, on a range of even
 * values and on one with an odd value.
 */
TEST(AllOfTest, IsComputedByTheCompiler) {
  static_assert(utl::all_of(kEven.begin(), kEven.end(), IsEven));
  static_assert(!utl::all_of(kOneOdd.begin(), kOneOdd.end(), IsEven));
}

}  // namespace
}  // namespace utl_test
