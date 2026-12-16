// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// optional<T&>: a reference to a T that lies elsewhere, or none.

#include <gtest/gtest.h>
#include <utl/array.h>
#include <utl/optional.h>
#include <utl/optional_error.h>
#include <utl/result.h>

#include <type_traits>
#include <utility>

#include "test/support/alpha_error.h"
#include "test/support/fixtures/unit/utl/optional_reference_fixture.h"

namespace utl_test {
namespace {

using utl::nullopt;
using utl::optional;

// Tests, as the compiler sees it, what an optional<T&> is: a pointer, null if
// empty, that owns nothing, so that it costs no more than one.
TEST(OptionalReferenceTest, IsAPointerThatOwnsNothing) {
  static_assert(sizeof(optional<int&>) == sizeof(int*));
  static_assert(std::is_trivially_copyable_v<optional<int&>>);
  static_assert(std::is_same_v<optional<int&>::value_type, int>);
}

// Whether ValueOr() takes an argument of type T, so that the deleted overload
// for a temporary can be checked at compile time.
template <typename T, typename = void>
struct ValueOrTakesImpl : std::false_type {};
template <typename T>
struct ValueOrTakesImpl<
    T, std::void_t<decltype(std::declval<optional<int&>>().ValueOr(
           std::declval<T>()))>> : std::true_type {};
template <typename T>
constexpr bool kValueOrTakes{ValueOrTakesImpl<T>::value};

// Tests, as the compiler sees them, a temporary to bind to, of the type or of a
// derived one, and one given as the fallback: all are refused.
TEST(OptionalReferenceTest, NeverBindsToATemporary) {
  static_assert(std::is_constructible_v<optional<int&>, int&>);
  static_assert(!std::is_constructible_v<optional<int&>, int>);
  static_assert(!std::is_constructible_v<optional<int const&>, int>);
  static_assert(!std::is_constructible_v<optional<Base const&>, Derived>);
  static_assert(kValueOrTakes<int&> && !kValueOrTakes<int>);
}

int constant_target{0};

// Tests, as the compiler sees them, one of an object with static storage and
// an empty one, each of which is a constant.
TEST(OptionalReferenceTest, IsAConstantOfAStaticObjectOrEmpty) {
  constexpr optional<int&> kConstant{constant_target};
  static_assert(kConstant.HasValue() && (&*kConstant == &constant_target));
  static_assert(!optional<int&>{}.HasValue());
}

// Tests a value not found and one found, which refers to the element itself.
TEST(OptionalReferenceTest, EmptyOrAReference) {
  utl::array<int, 3> values{{0, 1, 7}};
  optional<int&> const none{Find(values, 42)};
  optional<int&> const found{Find(values, 7)};
  EXPECT_FALSE(none.HasValue());
  EXPECT_FALSE(static_cast<bool>(none));
  EXPECT_EQ(none, nullopt);
  EXPECT_TRUE(found.HasValue());
  EXPECT_EQ(&*found, &values[2]);
  EXPECT_EQ(found.operator->(), &values[2]);
}

// Tests * and -> of a const optional, which still write to the object, and of
// a class without a default constructor.
TEST(OptionalReferenceTest, WritesThrough) {
  utl::array<int, 3> values{{0, 1, 7}};
  optional<int&> const found{Find(values, 7)};
  *found = 8;  // A const optional<int&> still gives an int&
  EXPECT_EQ(values[2], 8);

  Led led{13};
  optional<Led&> const some{led};
  some->On();
  EXPECT_TRUE(led.on());
  EXPECT_EQ((*some).pin(), 13);
}

/*
 * Tests each way to bind an optional again, in turn on one object.
 * - Another object assigned is referred to, and the first left unwritten.
 * - A copy refers to the same object.
 * - nullopt, reset() and {} empty it; emplace() binds it and gives the object.
 */
TEST(OptionalReferenceTest, AssigningRebinds) {
  int first{1};
  int second{2};
  optional<int&> reference{first};
  reference = second;
  EXPECT_EQ(&*reference, &second);
  EXPECT_EQ(first, 1);  // Rebound, not written

  optional<int&> const copy{reference};
  EXPECT_EQ(&*copy, &second);

  reference = nullopt;
  EXPECT_FALSE(reference.HasValue());
  EXPECT_EQ(&reference.emplace(first), &first);
  EXPECT_EQ(&*reference, &first);
  reference.reset();
  EXPECT_FALSE(reference.HasValue());
  reference = first;
  reference = {};
  EXPECT_FALSE(reference.HasValue());
}

/*
 * Tests the conversions a pointer allows and those it does not.
 * - As the compiler sees them: a const added and a derived class to its base
 *   convert; a const taken away, a base to a derived class and a long to an
 *   int do not.
 * - A derived class converts to its base, and a non-const to a const, each
 *   empty or not.
 */
TEST(OptionalReferenceTest, ConvertsAsAPointer) {
  static_assert(std::is_convertible_v<optional<int&>, optional<int const&>>);
  static_assert(std::is_convertible_v<optional<Derived&>, optional<Base&>>);
  static_assert(!std::is_convertible_v<optional<int const&>, optional<int&>>);
  static_assert(!std::is_convertible_v<optional<Base&>, optional<Derived&>>);
  static_assert(!std::is_convertible_v<optional<long&>,  // NOLINT
                                       optional<int&>>);

  Derived derived;
  optional<Derived&> const some{derived};
  optional<Base&> const base{some};
  EXPECT_EQ(&*base, &derived);
  optional<Derived&> const nothing;
  optional<Base&> const empty{nothing};
  EXPECT_FALSE(empty.HasValue());

  int value{4};
  optional<int const&> const read_only{optional<int&>{value}};
  EXPECT_EQ(&*read_only, &value);
  optional<int&> const no_int;
  optional<int const&> const none{no_int};
  EXPECT_FALSE(none.HasValue());
}

// Tests value() and OkOr(), each of which gives a Result<T&> of the object, or
// of OptionalError::kEmpty or the error named.
TEST(OptionalReferenceTest, ValueAndOkOrReturnAResult) {
  int target{3};
  optional<int&> const some{target};
  optional<int&> const none;
  utl::Result<int&> const value{some.value()};
  EXPECT_EQ(&value.value(), &target);
  EXPECT_EQ(none.value().status(), utl::OptionalError::kEmpty);
  EXPECT_EQ(&some.OkOr(AlphaError::kFirst).value(), &target);
  EXPECT_EQ(none.OkOr(AlphaError::kFirst).status(), AlphaError::kFirst);
}

// Tests the object and the fallback, each given by reference: what is done to
// the fallback is done to the object handed in, not to a copy.
TEST(OptionalReferenceTest, ValueOrGivesAReference) {
  Led led{13};
  Led spare{7};
  optional<Led&> const some{led};
  optional<Led&> const none;
  EXPECT_EQ(&some.ValueOr(spare), &led);
  none.ValueOr(spare).On();  // The spare itself, not a copy
  EXPECT_TRUE(spare.on());
}

// Tests a function handed the object, which gives an optional of a value, and
// an empty optional, which stays empty.
TEST(OptionalReferenceTest, AndThen) {
  int target{3};
  optional<int&> const some{target};
  optional<int&> const none;
  auto const twice{[](int& value) { return optional<int>{value * 2}; }};
  EXPECT_EQ(some.AndThen(twice), 6);
  EXPECT_EQ(none.AndThen(twice), nullopt);
}

// Tests a function that writes through the reference it is handed, and one
// that returns it, which gives an optional of the same object.
TEST(OptionalReferenceTest, MapGetsTheReference) {
  int target{3};
  optional<int&> const some{target};
  some.Map([](int& value) { return value += 1; });
  EXPECT_EQ(target, 4);
  // A function that returns a reference gives an optional of one.
  optional<int&> const same{some.Map([](int& value) -> int& { return value; })};
  EXPECT_EQ(&*same, &target);
}

// Tests an empty optional, which stays empty without the function called.
TEST(OptionalReferenceTest, MapCallsNothingWhenEmpty) {
  optional<int&> const none;
  int calls{0};
  optional<int> const mapped{none.Map([&calls](int&) {
    ++calls;
    return 1;
  })};
  EXPECT_EQ(mapped, nullopt);
  EXPECT_EQ(calls, 0);
}

// Tests an empty optional, which takes the reference the function gives, and
// one that refers to an object, which keeps it.
TEST(OptionalReferenceTest, OrElse) {
  int target{3};
  int other{9};
  optional<int&> const some{target};
  optional<int&> const none;
  auto const fallback{[&other] { return optional<int&>{other}; }};
  EXPECT_EQ(&*none.OrElse(fallback), &other);
  EXPECT_EQ(&*some.OrElse(fallback), &target);
}

// Tests two objects of equal value, which compare equal, as == compares what
// is referred to, not where it lies; and an empty optional, equal to none.
TEST(OptionalReferenceTest, ComparesTheObjects) {
  int a{5};
  int b{5};
  int c{6};
  optional<int&> const none;
  EXPECT_EQ(optional<int&>{a}, optional<int&>{b});  // Equal values, two objects
  EXPECT_NE(optional<int&>{a}, optional<int&>{c});
  EXPECT_NE(optional<int&>{a}, none);
  EXPECT_NE(none, optional<int&>{a});
  EXPECT_EQ(none, optional<int&>{});
  EXPECT_TRUE((optional<int&>{a} == 5) && (5 == optional<int&>{a}));
  EXPECT_TRUE((optional<int&>{a} != 6) && (6 != optional<int&>{a}));
  EXPECT_TRUE((none != 5) && !(none == 5));
}

// Tests the object, and a fallback made by a function, each given by
// reference.
TEST(OptionalReferenceTest, ValueOrElseGivesAReference) {
  int target{3};
  int other{9};
  optional<int&> const some{target};
  optional<int&> const none;
  auto const fallback{[&other]() -> int& { return other; }};
  EXPECT_EQ(&some.ValueOrElse(fallback), &target);
  EXPECT_EQ(&none.ValueOrElse(fallback), &other);
}

/*
 * Tests the two functions that look at the object, each with one that refers
 * to an object and an empty one.
 * - Inspect() sees the object, and the optional still refers to it.
 * - Filter() keeps the reference where the condition holds, else is empty.
 */
TEST(OptionalReferenceTest, InspectAndFilterPassTheReferenceOn) {
  int target{4};
  optional<int&> const some{target};
  optional<int&> const none;
  int seen{0};
  auto const look{[&seen](int const& value) { seen = value; }};
  EXPECT_EQ(&*some.Inspect(look), &target);
  EXPECT_EQ(seen, 4);
  EXPECT_FALSE(none.Inspect(look).HasValue());
  auto const even{[](int const& value) { return (value % 2) == 0; }};
  EXPECT_EQ(&*some.Filter(even), &target);
  EXPECT_FALSE(some.Filter([](int const&) { return false; }).HasValue());
  EXPECT_FALSE(none.Filter(even).HasValue());
}

}  // namespace
}  // namespace utl_test
