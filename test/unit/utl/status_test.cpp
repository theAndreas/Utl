// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Status: ok or an Error, and its fluent functions.

#include <gtest/gtest.h>
#include <utl/error.h>
#include <utl/result.h>
#include <utl/status.h>

#include <cstddef>
#include <string>
#include <type_traits>

#include "test/support/alpha_error.h"
#include "test/support/beta_error.h"
#include "test/support/fixtures/unit/utl/status_fixture.h"
#include "test/support/string_print.h"

namespace utl_test {
namespace {

/*!
 * Test that the status of success, made by Ok() or by default, has no error,
 * and "ok" as its text.
 */
TEST(StatusTest, OkHasNoError) {
  Status const ok{Status::Ok()};
  EXPECT_TRUE(ok.IsOk());
  EXPECT_EQ(ok.error(), nullptr);
  EXPECT_EQ(ok, Status{});
  EXPECT_STREQ(reinterpret_cast<char const*>(ok.Message()), "ok");
}

/*!
 * Test that a status of an error compares with a code and with an Error,
 * either way round, and is unequal to one of another group and to ok.
 */
TEST(StatusTest, HoldsItsError) {
  Status const status{AlphaError::kSecond};
  EXPECT_FALSE(status.IsOk());
  ASSERT_NE(status.error(), nullptr);
  EXPECT_EQ(*status.error(), AlphaError::kSecond);
  EXPECT_EQ(status, AlphaError::kSecond);
  EXPECT_EQ(status, Error{AlphaError::kSecond});
  EXPECT_EQ(Error{AlphaError::kSecond}, status);
  EXPECT_NE(status, BetaError::kFirst);
  EXPECT_NE(status, Status::Ok());
}

/*!
 * Test that the message of an error is the text of a group whose texts are
 * on, and none of one whose are not.
 */
TEST(StatusTest, MessageOfAnError) {
  UseAlphaMessages();
  EXPECT_STREQ(
      reinterpret_cast<char const*>(Status{AlphaError::kFirst}.Message()),
      "alpha first");
  EXPECT_STREQ(
      reinterpret_cast<char const*>(Status{BetaError::kFirst}.Message()), "");
}

/*!
 * Test that a Status may be dropped without a warning, as a sketch drops the
 * status of SetText(); the tests are built with -Werror, so a [[nodiscard]]
 * back on the type fails this file.
 */
TEST(StatusTest, MayBeDropped) {
  StatusToDrop();
  ResultOfVoidToDrop();
}

/*!
 * Test that a status prints ok or its error, and gives the count of what it
 * printed.
 *
 * - Ok prints "ok"
 * - an error of a group whose texts are on prints the group and the text
 * - one of a group whose texts are off prints the group and the code
 */
TEST(StatusTest, PrintsOkOrTheError) {
  StringPrint ok;
  EXPECT_EQ(Status::Ok().PrintTo(ok), 2u);
  EXPECT_EQ(ok.text, "ok");
  UseAlphaMessages();
  StringPrint alpha;
  size_t const count{Status{AlphaError::kFirst}.PrintTo(alpha)};
  EXPECT_EQ(count, alpha.text.size());
  EXPECT_EQ(alpha.text, "alpha: alpha first");
  StringPrint beta;
  static_cast<void>(Status{BetaError::kFirst}.PrintTo(beta));
  EXPECT_EQ(beta.text, "beta: 0");
}

/*!
 * Test that ok followed by a function that returns a Status and by one that
 * returns a Result gives the outcome of the function.
 */
TEST(StatusTest, AndThenGoesOnWhenOk) {
  EXPECT_EQ(Status::Ok().AndThen([] { return Status{AlphaError::kSecond}; }),
            AlphaError::kSecond);
  EXPECT_EQ(Status::Ok().AndThen([] { return Result<int>{5}; }).ValueOr(0), 5);
}

/*!
 * Test that an error followed by a function that returns a Status and by one
 * that returns a Result calls neither, and passes the error on.
 */
TEST(StatusTest, AndThenStopsAtAnError) {
  int calls{0};
  Status const stopped{Status{AlphaError::kFirst}.AndThen([&calls] {
    ++calls;
    return Status::Ok();
  })};
  EXPECT_EQ(stopped, AlphaError::kFirst);
  EXPECT_EQ(calls, 0);
  Result<int> const no_value{
      Status{AlphaError::kFirst}.AndThen([] { return Result<int>{5}; })};
  EXPECT_EQ(no_value.status(), AlphaError::kFirst);
}

/*!
 * Test that OrElse() hands an error to the function, which turns it into ok,
 * and does not call the function for ok.
 */
TEST(StatusTest, OrElseGetsTheErrorAndRecovers) {
  Status const recovered{
      Status(AlphaError::kFirst).OrElse([](Error const& error) {
        return (error == AlphaError::kFirst) ? Status::Ok()
                                             : Status{BetaError::kFirst};
      })};
  EXPECT_TRUE(recovered.IsOk());
  int calls{0};
  Status const untouched{Status::Ok().OrElse([&calls](Error const&) {
    ++calls;
    return Status{AlphaError::kFirst};
  })};
  EXPECT_TRUE(untouched.IsOk());
  EXPECT_EQ(calls, 0);
}

/*!
 * Test that InspectError() calls a function that sees the error, passes the
 * error on unchanged, and does not call the function for ok.
 */
TEST(StatusTest, InspectErrorLooksAndPassesOn) {
  int seen{0};
  auto const count{[&seen](Error const& error) {
    seen = (error == AlphaError::kFirst) ? 1 : 2;
  }};
  Status const failed{AlphaError::kFirst};
  EXPECT_EQ(failed.InspectError(count), AlphaError::kFirst);
  EXPECT_EQ(seen, 1);
  seen = 0;
  EXPECT_TRUE(Status::Ok().InspectError(count).IsOk());
  EXPECT_EQ(seen, 0);
}

/*!
 * Test that MapError() says an error in another group, by a function that
 * returns a code, and passes ok on as it is.
 */
TEST(StatusTest, MapErrorSaysItInAnotherGroup) {
  auto const to_beta{[](Error const&) { return BetaError::kFirst; }};
  Status const failed{AlphaError::kFirst};
  EXPECT_EQ(failed.MapError(to_beta), BetaError::kFirst);
  EXPECT_TRUE(Status::Ok().MapError(to_beta).IsOk());
  // An Error works as well as a code.
  EXPECT_EQ(
      failed.MapError([](Error const&) { return Error{BetaError::kFirst}; }),
      BetaError::kFirst);
}

/*!
 * Test that ConsumeError() calls a function for an error and not for ok, and
 * ends a chain, so that nothing is left to drop.
 */
TEST(StatusTest, ConsumeErrorEndsAChain) {
  int seen{0};
  auto const count{[&seen](Error const&) { ++seen; }};
  Status const failed{AlphaError::kFirst};
  failed.ConsumeError(count);
  Status::Ok().ConsumeError(count);
  EXPECT_EQ(seen, 1);
  // A Result<void> is a Status: Map() of a function that returns nothing,
  // then ConsumeError(), deals with both ends, and nothing is left to drop.
  Result<int> const value{7};
  value.Map([&seen](int v) { seen += v; }).ConsumeError(count);
  EXPECT_EQ(seen, 8);
}

/*!
 * Test that the checks on what `f` returns let pass what they should, at
 * their edges; the cases they stop lie in test/compile_fail/.
 */
TEST(StatusTest, FluentFunctionsTakeWhatTheyShould) {
  Status const failed{AlphaError::kFirst};
  // MapError(): an Error by reference is an Error.
  Error const beta{BetaError::kFirst};
  EXPECT_EQ(
      failed.MapError([&beta](Error const&) -> Error const& { return beta; }),
      BetaError::kFirst);
  // AndThen(): a Result<void> is a Result, a const Result one as well.
  EXPECT_TRUE(Status::Ok().AndThen([] { return Result<void>::Ok(); }).IsOk());
  EXPECT_EQ(
      Status::Ok().AndThen([]() -> Result<int> const { return 2; }).ValueOr(0),
      2);
}

/*!
 * Test that status() of a temporary Result<void> gives a copy, not a
 * reference into what ends with the statement.
 */
TEST(StatusTest, AResultOfVoidGivesItsStatusOfATemporaryAsACopy) {
  static_assert(std::is_same_v<decltype(Result<void>{}.status()), Status>);

  EXPECT_TRUE(Result<void>{}.status().IsOk());
}

}  // namespace
}  // namespace utl_test
