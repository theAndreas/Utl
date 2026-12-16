// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Result<T&>: a reference to a T that lies elsewhere, or an Error.

#include <gtest/gtest.h>
#include <utl/array.h>
#include <utl/error.h>
#include <utl/result.h>
#include <utl/status.h>

#include <cstddef>
#include <type_traits>
#include <utility>

#include "test/support/alpha_error.h"
#include "test/support/beta_error.h"
#include "test/support/fixtures/unit/utl/result_reference_fixture.h"

namespace utl_test {
namespace {

using utl::Error;
using utl::Result;
using utl::Status;

// Whether ValueOr() takes an argument of type T, so that the deleted overload
// for a temporary can be checked at compile time.
template <typename T, typename = void>
struct ValueOrTakesImpl : std::false_type {};
template <typename T>
struct ValueOrTakesImpl<
    T, std::void_t<decltype(std::declval<Result<int&>>().ValueOr(
           std::declval<T>()))>> : std::true_type {};
template <typename T>
constexpr bool kValueOrTakes{ValueOrTakesImpl<T>::value};

// Tests, as the compiler sees them, a temporary to bind to and one given as
// the fallback: both are refused, as the reference would outlive them.
TEST(ResultReferenceTest, NeverBindsToATemporary) {
  static_assert(std::is_constructible_v<Result<int&>, int&>);
  static_assert(!std::is_constructible_v<Result<int&>, int>);
  static_assert(!std::is_constructible_v<Result<int const&>, int>);
  static_assert(kValueOrTakes<int&> && !kValueOrTakes<int>);
}

// Tests a reference found, which reads and writes the element itself, even
// through a const Result.
TEST(ResultReferenceTest, HoldsAReference) {
  utl::array<int, 3> values{{0, 1, 7}};
  Result<int&> const found{Get(values, 2)};
  EXPECT_TRUE(found.IsOk());
  EXPECT_EQ(found.error(), nullptr);
  EXPECT_TRUE(found.status().IsOk());
  EXPECT_EQ(&found.value(), &values[2]);
  found.value() = 8;  // A const Result<int&> still gives an int&
  EXPECT_EQ(values[2], 8);
}

// Tests a Result made of a code and one made of an Error, each of which holds
// and reports its error.
TEST(ResultReferenceTest, HoldsAnError) {
  utl::array<int, 3> values{{0, 1, 7}};
  Result<int&> const missing{Get(values, 3)};
  EXPECT_FALSE(missing.IsOk());
  EXPECT_EQ(missing.status(), BetaError::kFirst);
  ASSERT_NE(missing.error(), nullptr);
  EXPECT_EQ(*missing.error(), BetaError::kFirst);
  Result<int&> const from_error{Error{AlphaError::kFirst}};
  EXPECT_EQ(from_error.status(), AlphaError::kFirst);
}

// Tests an assignment of another object, which the Result then refers to,
// leaving the first unwritten, and of an error, which replaces the reference.
TEST(ResultReferenceTest, AssigningRebinds) {
  int first{1};
  int second{2};
  Result<int&> reference{first};
  reference = second;
  EXPECT_EQ(&reference.value(), &second);
  EXPECT_EQ(first, 1);  // Rebound, not written
  reference = AlphaError::kFirst;
  EXPECT_EQ(reference.status(), AlphaError::kFirst);
}

/*
 * Tests the conversions a pointer allows and those it does not.
 * - As the compiler sees them: a const added and a derived class to its base
 *   convert, a const taken away and a base to a derived class do not.
 * - A reference to a derived class converts to its base, an error passes on.
 */
TEST(ResultReferenceTest, ConvertsAsAPointer) {
  struct Base {
    int id{0};
  };
  struct Derived : Base {};
  static_assert(std::is_convertible_v<Result<int&>, Result<int const&>>);
  static_assert(std::is_convertible_v<Result<Derived&>, Result<Base&>>);
  static_assert(!std::is_convertible_v<Result<int const&>, Result<int&>>);
  static_assert(!std::is_convertible_v<Result<Base&>, Result<Derived&>>);

  Derived derived;
  Result<Base&> const base{Result<Derived&>{derived}};
  EXPECT_EQ(&base.value(), &derived);
  Result<Base const&> const failed{Result<Derived&>{AlphaError::kSecond}};
  EXPECT_EQ(failed.status(), AlphaError::kSecond);
}

// Tests the element and the fallback, each given by reference: what is written
// to the fallback lands in the object handed in.
TEST(ResultReferenceTest, ValueOrGivesAReference) {
  utl::array<int, 3> values{{0, 1, 7}};
  int fallback{9};
  EXPECT_EQ(&Get(values, 1).ValueOr(fallback), &values[1]);
  Get(values, 5).ValueOr(fallback) = 10;  // The fallback itself
  EXPECT_EQ(fallback, 10);
}

/*
 * Tests a chain that walks the array, and one that returns a Status.
 * - Two steps from the first element reach the element itself, the last.
 * - A step beyond the last gives the error.
 * - A function that returns a Status makes the chain a Status.
 */
TEST(ResultReferenceTest, AndThenChainsAndStops) {
  utl::array<int, 3> values{{0, 1, 7}};
  auto const next{[&values](int& value) {
    return Get(values, static_cast<size_t>(value) + 1);
  }};
  EXPECT_EQ(&Get(values, 0).AndThen(next).AndThen(next).value(), &values[2]);
  EXPECT_EQ(Get(values, 2).AndThen(next).status(), BetaError::kFirst);
  Status const checked{Get(values, 2).AndThen([](int& value) {
    return (value == 7) ? Status::Ok() : AlphaError::kFirst;
  })};
  EXPECT_TRUE(checked.IsOk());
}

// Tests an error, which passes on to a Result of a value without the function
// called.
TEST(ResultReferenceTest, AndThenCallsNothingOnAnError) {
  utl::array<int, 3> values{{0, 1, 7}};
  int calls{0};
  Result<int> const chained{Get(values, 4).AndThen([&calls](int&) {
    ++calls;
    return Result<int>{0};
  })};
  EXPECT_EQ(chained.status(), BetaError::kFirst);
  EXPECT_EQ(calls, 0);
}

// Tests a function that returns nothing, one that returns a value and one that
// returns a reference, each handed the element itself.
TEST(ResultReferenceTest, MapGetsTheReference) {
  utl::array<int, 3> values{{0, 1, 7}};
  // One that returns nothing writes through it, and gives a Result<void>.
  Result<void> const set{Get(values, 1).Map([](int& value) { value = 5; })};
  EXPECT_TRUE(set.IsOk());
  EXPECT_EQ(values[1], 5);
  EXPECT_EQ(Get(values, 1).Map([](int& value) { return value * 2; }).value(),
            10);
  Result<int&> const same{
      Get(values, 1).Map([](int& value) -> int& { return value; })};
  EXPECT_EQ(&same.value(), &values[1]);
}

// Tests an error, which passes on to a Result of a value without the function
// called.
TEST(ResultReferenceTest, MapCallsNothingOnAnError) {
  utl::array<int, 3> values{{0, 1, 7}};
  int calls{0};
  Result<int> const mapped{Get(values, 4).Map([&calls](int&) {
    ++calls;
    return 1;
  })};
  EXPECT_EQ(mapped.status(), BetaError::kFirst);
  EXPECT_EQ(calls, 0);
}

// Tests an error that the function turns into a reference to another object,
// and an element it keeps.
TEST(ResultReferenceTest, OrElseRecoversOrKeeps) {
  utl::array<int, 3> values{{0, 1, 7}};
  int other{9};
  auto const fallback{[&other](Error const&) -> int& { return other; }};
  EXPECT_EQ(&Get(values, 4).OrElse(fallback).value(), &other);
  EXPECT_EQ(&Get(values, 0).OrElse(fallback).value(), values.data());
}

// Tests a Result of a value whose function returns a reference into an array,
// as an index that is mapped to its element.
TEST(ResultReferenceTest, MapOfAValueGivesAReference) {
  // Result<T>::Map() with a function that returns a reference gives a
  // Result<T&>.
  utl::array<int, 3> values{{0, 1, 7}};
  Result<size_t> const index{size_t{2}};
  Result<int&> const element{
      index.Map([&values](size_t at) -> int& { return values[at]; })};
  EXPECT_EQ(&element.value(), &values[2]);
}

// Tests the element, and a fallback made from the error, each given by
// reference.
TEST(ResultReferenceTest, ValueOrElseGivesAReference) {
  utl::array<int, 3> values{{0, 1, 7}};
  int other{9};
  auto const fallback{[&other](Error const&) -> int& { return other; }};
  EXPECT_EQ(&Get(values, 1).ValueOrElse(fallback), &values[1]);
  EXPECT_EQ(&Get(values, 4).ValueOrElse(fallback), &other);
}

// Tests a function that sees the element, after which the Result still refers
// to it, and an error the function is not called for.
TEST(ResultReferenceTest, InspectPassesTheReferenceOn) {
  utl::array<int, 3> values{{0, 1, 7}};
  int seen{0};
  auto const look{[&seen](int const& value) { seen = value; }};
  EXPECT_EQ(&Get(values, 2).Inspect(look).value(), &values[2]);
  EXPECT_EQ(seen, 7);
  seen = 0;
  EXPECT_EQ(Get(values, 4).Inspect(look).status(), BetaError::kFirst);
  EXPECT_EQ(seen, 0);
}

/*
 * Tests the two functions on the error, each with an error and an element.
 * - InspectError() sees the error alone, and both pass on as they are.
 * - MapError() says the error in another group, and the element passes on.
 */
TEST(ResultReferenceTest, InspectErrorAndMapErrorPassItOn) {
  utl::array<int, 3> values{{0, 1, 7}};
  int seen{0};
  auto const count{[&seen](Error const&) { ++seen; }};
  EXPECT_EQ(Get(values, 4).InspectError(count).status(), BetaError::kFirst);
  EXPECT_EQ(&Get(values, 0).InspectError(count).value(), values.data());
  EXPECT_EQ(seen, 1);
  auto const to_alpha{[](Error const&) { return AlphaError::kFirst; }};
  EXPECT_EQ(Get(values, 4).MapError(to_alpha).status(), AlphaError::kFirst);
  EXPECT_EQ(&Get(values, 2).MapError(to_alpha).value(), &values[2]);
}

// Tests status() of a temporary, which gives a copy, not a reference into what
// ends with the statement.
TEST(ResultReferenceTest, GivesTheStatusOfATemporaryAsACopy) {
  int object{1};
  static_assert(
      std::is_same_v<decltype(Result<int&>{object}.status()), Status>);

  EXPECT_TRUE(Result<int&>{object}.status().IsOk());
}

}  // namespace
}  // namespace utl_test
