// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Overload: several lambdas as one object to call.

#include <gtest/gtest.h>
#include <utl/overload.h>

#include <cstdint>

namespace utl_test {
namespace {

using utl::Overload;

// Tests three lambdas of unrelated parameter types, each picked by its
// argument.
TEST(OverloadTest, CallsTheLambdaThatTakesTheArgument) {
  auto const describe{Overload([](int32_t) { return 'i'; },
                               [](char const*) { return 's'; },
                               [](bool) { return 'b'; })};

  EXPECT_EQ(describe(int32_t{5}), 'i');
  EXPECT_EQ(describe("text"), 's');
  EXPECT_EQ(describe(true), 'b');
}

// Tests two lambdas an argument converts to both, where the exact match wins,
// as among overloaded functions.
TEST(OverloadTest, ChoosesTheBestMatchAsAmongOverloads) {
  auto const describe{
      Overload([](int64_t) { return 'l'; }, [](int16_t) { return 's'; })};

  EXPECT_EQ(describe(int16_t{1}), 's');
  EXPECT_EQ(describe(int64_t{1}), 'l');
}

// Tests lambdas with captures of their own, each of which only its lambda
// changes.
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

// Tests the least number of lambdas, one.
TEST(OverloadTest, TakesASingleLambda) {
  auto const twice{Overload([](int32_t value) { return 2 * value; })};

  EXPECT_EQ(twice(int32_t{21}), 42);
}

// Tests a mutable lambda, whose state the second call sees.
TEST(OverloadTest, CallsAMutableLambdaThatChangesItself) {
  auto count{Overload([calls = int32_t{0}]() mutable { return ++calls; })};

  count();

  EXPECT_EQ(count(), 2);
}

}  // namespace
}  // namespace utl_test
