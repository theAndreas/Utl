// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Result<T> and Result<void>: a value or an Error, and the fluent functions.

#include <gtest/gtest.h>
#include <utl/error.h>
#include <utl/result.h>
#include <utl/status.h>

#include <type_traits>

#include "test/support/alpha_error.h"
#include "test/support/beta_error.h"
#include "test/support/fixtures/unit/utl/result_fixture.h"

namespace utl_test {
namespace {

/*!
 * Test that a Result that holds a value has no error, and its status is ok.
 */
TEST(ResultTest, HoldsAValue) {
  Result<int> const result{Get(2)};
  EXPECT_TRUE(result.IsOk());
  EXPECT_EQ(result.value(), 20);
  EXPECT_EQ(result.error(), nullptr);
  EXPECT_TRUE(result.status().IsOk());
}

/*!
 * Test that a Result made of a code and one made of an Error each hold and
 * report their error.
 */
TEST(ResultTest, HoldsAnError) {
  Result<int> const result{Get(3)};
  EXPECT_FALSE(result.IsOk());
  ASSERT_NE(result.error(), nullptr);
  EXPECT_EQ(*result.error(), BetaError::kFirst);
  EXPECT_EQ(result.status(), BetaError::kFirst);
  EXPECT_EQ(Result<int>{Error{AlphaError::kFirst}}.status(),
            AlphaError::kFirst);
}

/*!
 * Test that the fallback is given only where the Result holds an error.
 */
TEST(ResultTest, ValueOr) {
  EXPECT_EQ(Get(1).ValueOr(-1), 10);
  EXPECT_EQ(Get(5).ValueOr(-1), -1);
}

/*!
 * Test that a value goes through the function, and an error passes on without
 * a call.
 */
TEST(ResultTest, MapChangesTheValue) {
  EXPECT_EQ(Get(2).Map([](int value) { return value + 1; }).ValueOr(0), 21);
  int calls{0};
  Result<bool> const mapped{Get(5).Map([&calls](int) {
    ++calls;
    return true;
  })};
  EXPECT_EQ(mapped.status(), BetaError::kFirst);
  EXPECT_EQ(calls, 0);
}

/*!
 * Test that a chain of functions that may fail stops at an error, and that one
 * that returns a Status makes the chain a Status.
 *
 * - two that succeed give the value of the last
 * - an error in the middle passes on, and the function after it is not called
 * - a function that returns a Status makes the chain a Status
 */
TEST(ResultTest, AndThenChainsAndStops) {
  EXPECT_EQ(Get(0).AndThen([](int) { return Get(2); }).ValueOr(0), 20);
  int calls{0};
  Result<int> const broken{
      Get(1).AndThen([](int) { return Get(9); }).AndThen([&calls](int value) {
        ++calls;
        return Get(value);
      })};
  EXPECT_EQ(broken.status(), BetaError::kFirst);
  EXPECT_EQ(calls, 0);
  Status const checked{Get(2).AndThen([](int value) {
    return (value == 20) ? Status::Ok() : Status{AlphaError::kFirst};
  })};
  EXPECT_TRUE(checked.IsOk());
}

/*!
 * Test that the function turns an error into a value, and is not called for a
 * value.
 */
TEST(ResultTest, OrElseRecoversOrKeeps) {
  EXPECT_EQ(Get(9).OrElse([](Error const&) { return 7; }).ValueOr(0), 7);
  int calls{0};
  Result<int> const kept{Get(1).OrElse([&calls](Error const&) {
    ++calls;
    return Result<int>{0};
  })};
  EXPECT_EQ(kept.value(), 10);
  EXPECT_EQ(calls, 0);
}

/*!
 * Test that a Result<void>, ok and with an error, converts to a Status and
 * back, as a function that returns one may hand on the other.
 */
TEST(ResultVoidTest, IsAStatus) {
  Result<void> const ok{Result<void>::Ok()};
  EXPECT_TRUE(ok.IsOk());
  EXPECT_EQ(ok, Result<void>{});
  Result<void> const failed{AlphaError::kFirst};
  Status const status{failed};
  EXPECT_EQ(status, AlphaError::kFirst);
  EXPECT_EQ(failed.status(), AlphaError::kFirst);
  Result<void> const from_status{Status{BetaError::kFirst}};
  EXPECT_EQ(from_status, BetaError::kFirst);
}

/*!
 * Test that a function that returns nothing gives a Result<void>, and is called
 * for a value only.
 */
TEST(ResultVoidTest, MapOfAFunctionThatReturnsNothing) {
  int stored{0};
  Result<void> const done{Get(2).Map([&stored](int value) { stored = value; })};
  EXPECT_TRUE(done.IsOk());
  EXPECT_EQ(stored, 20);
  stored = 0;
  Result<void> const not_done{
      Get(9).Map([&stored](int value) { stored = value; })};
  EXPECT_EQ(not_done, BetaError::kFirst);
  EXPECT_EQ(stored, 0);
}

/*!
 * Test that Map() of a Result<void> takes a function of no argument, called
 * only where the Result is ok.
 *
 * - ok, a function that returns a value gives a Result of it
 * - an error passes on, and the function is not called
 * - ok, a function that returns nothing is called once, for a Result<void>
 */
TEST(ResultVoidTest, MapMakesAValue) {
  EXPECT_EQ(Result<void>::Ok().Map([] { return 5; }).ValueOr(0), 5);
  int calls{0};
  Result<int> const none{Result<void>{AlphaError::kFirst}.Map([&calls] {
    ++calls;
    return 5;
  })};
  EXPECT_EQ(none.status(), AlphaError::kFirst);
  EXPECT_EQ(calls, 0);
  int printed{0};
  Result<void> const nothing{Result<void>::Ok().Map([&printed] { ++printed; })};
  EXPECT_TRUE(nothing.IsOk());
  EXPECT_EQ(printed, 1);
}

/*!
 * Test that the fallback is made from the error, and not for a value, as making
 * it may cost more than a fallback given ready.
 */
TEST(ResultTest, ValueOrElseMakesTheFallbackFromTheError) {
  int calls{0};
  auto const fallback{[&calls](Error const& error) {
    ++calls;
    return (error == BetaError::kFirst) ? -1 : -2;
  }};
  EXPECT_EQ(Get(1).ValueOrElse(fallback), 10);
  EXPECT_EQ(calls, 0);
  EXPECT_EQ(Get(5).ValueOrElse(fallback), -1);
  EXPECT_EQ(calls, 1);
}

/*!
 * Test that the function sees the value, which passes on unchanged, and is not
 * called for an error.
 */
TEST(ResultTest, InspectLooksAtTheValue) {
  int seen{0};
  auto const look{[&seen](int const& value) { seen = value; }};
  EXPECT_EQ(Get(2).Inspect(look).value(), 20);
  EXPECT_EQ(seen, 20);
  seen = 0;
  EXPECT_EQ(Get(5).Inspect(look).status(), BetaError::kFirst);
  EXPECT_EQ(seen, 0);
}

/*!
 * Test that the function sees the error, which passes on unchanged, and is not
 * called for a value.
 */
TEST(ResultTest, InspectErrorLooksAtTheError) {
  int seen{0};
  auto const look{[&seen](Error const&) { ++seen; }};
  EXPECT_EQ(Get(5).InspectError(look).status(), BetaError::kFirst);
  EXPECT_EQ(Get(2).InspectError(look).value(), 20);
  EXPECT_EQ(seen, 1);
}

/*!
 * Test that an error is said in another group, while a value passes on as it
 * is.
 */
TEST(ResultTest, MapErrorKeepsTheValue) {
  auto const to_alpha{[](Error const&) { return AlphaError::kSecond; }};
  EXPECT_EQ(Get(5).MapError(to_alpha).status(), AlphaError::kSecond);
  EXPECT_EQ(Get(1).MapError(to_alpha).value(), 10);
}

/*!
 * Test that value() of a temporary gives a copy, not a reference into what ends
 * with the statement.
 */
TEST(ResultTest, GivesTheValueOfATemporaryAsACopy) {
  static_assert(std::is_same_v<decltype(Result<int>{4}.value()), int>);

  EXPECT_EQ(Result<int>{4}.value(), 4);
}

/*!
 * Test that status() of a temporary gives a copy, not a reference into what
 * ends with the statement.
 */
TEST(ResultTest, GivesTheStatusOfATemporaryAsACopy) {
  static_assert(std::is_same_v<decltype(Result<int>{4}.status()), Status>);

  EXPECT_EQ(Result<int>{Error{AlphaError::kFirst}}.status(),
            AlphaError::kFirst);
}

}  // namespace
}  // namespace utl_test
