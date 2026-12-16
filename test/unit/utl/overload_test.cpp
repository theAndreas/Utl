// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Overload: several lambdas as one object to call.

#include <gtest/gtest.h>

#include <cstdint>

#include "test/support/fixtures/unit/utl/overload_fixture.h"

namespace utl_test {
namespace {

/*!
 * Test that of three lambdas of unrelated parameter types each is picked by its
 * argument.
 */
TEST(OverloadTest, CallsTheLambdaThatTakesTheArgument) {
  auto const describe{Overload([](int32_t) { return 'i'; },
                               [](char const*) { return 's'; },
                               [](bool) { return 'b'; })};

  EXPECT_EQ(describe(int32_t{5}), 'i');
  EXPECT_EQ(describe("text"), 's');
  EXPECT_EQ(describe(true), 'b');
}

/*!
 * Test that of two lambdas an argument converts to both, the exact match wins,
 * as among overloaded functions.
 */
TEST(OverloadTest, ChoosesTheBestMatchAsAmongOverloads) {
  auto const describe{
      Overload([](int64_t) { return 'l'; }, [](int16_t) { return 's'; })};

  EXPECT_EQ(describe(int16_t{1}), 's');
  EXPECT_EQ(describe(int64_t{1}), 'l');
}

/*!
 * Test that each lambda keeps captures of its own, which only it changes.
 */
TEST(OverloadTest, KeepsTheCapturesOfEachLambda) {
  int32_t sum{0};
  int32_t count{0};
  auto const add{Overload([&sum](int32_t value) { sum += value; },
                          [&count](char) { ++count; })};

  add(int32_t{3});
  add('x');
  add(int32_t{4});

  EXPECT_EQ(sum, 7);
  EXPECT_EQ(count, 1);
}

/*!
 * Test that the least number of lambdas, one, makes an Overload.
 */
TEST(OverloadTest, TakesASingleLambda) {
  auto const twice{Overload([](int32_t value) { return 2 * value; })};

  EXPECT_EQ(twice(int32_t{21}), 42);
}

/*!
 * Test that a mutable lambda keeps its state, which the second call sees.
 */
TEST(OverloadTest, CallsAMutableLambdaThatChangesItself) {
  auto count{Overload([calls = int32_t{0}]() mutable { return ++calls; })};

  count();

  EXPECT_EQ(count(), 2);
}

}  // namespace
}  // namespace utl_test
