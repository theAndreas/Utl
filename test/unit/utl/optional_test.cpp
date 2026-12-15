// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// optional: a value or none.

#include <gtest/gtest.h>
#include <utl/optional.h>
#include <utl/optional_error.h>

#include <type_traits>

#include "test/support/alpha_error.h"
#include "test/support/fixtures/unit/utl/optional_fixture.h"

namespace utl_test {
namespace {

using utl::nullopt;
using utl::optional;

// Tests an optional found and one not, each of which compares with nullopt,
// with another optional and with a value as what it holds.
TEST(OptionalTest, EmptyOrAValue) {
  optional<int> const none{Find(42)};
  optional<int> const found{Find(7)};
  EXPECT_FALSE(none.HasValue());
  EXPECT_FALSE(static_cast<bool>(none));
  EXPECT_EQ(none, nullopt);
  EXPECT_EQ(optional<int>{}, none);
  EXPECT_TRUE(found.HasValue());
  EXPECT_EQ(*found, 2);
  EXPECT_EQ(found, 2);
  EXPECT_NE(found, none);
  EXPECT_NE(found, 3);
}

// Tests a struct held, whose member -> and * read and write, through a const
// reference as well.
TEST(OptionalTest, ArrowReachesTheValue) {
  struct Pair {
    int first;
    int second;
  };
  optional<Pair> pair{Pair{1, 2}};
  EXPECT_EQ(pair->second, 2);
  pair->second = 3;
  optional<Pair> const& same{pair};
  EXPECT_EQ(same->second, 3);
  *pair = Pair{4, 5};
  EXPECT_EQ((*same).first, 4);
}

// Tests value() of an empty optional, which gives OptionalError::kEmpty where
// a standard one throws, and the fallback ValueOr() gives instead.
TEST(OptionalTest, ValueReturnsAResult) {
  EXPECT_EQ(Find(7).value().ValueOr(0), 2);
  EXPECT_EQ(Find(42).value().status(), utl::OptionalError::kEmpty);
  EXPECT_EQ(Find(7).ValueOr(9), 2);
  EXPECT_EQ(Find(42).ValueOr(9), 9);
}

// Tests an empty optional made a Result of the error the caller names, and one
// that holds a value, whose Result holds it.
TEST(OptionalTest, OkOrGivesYourError) {
  EXPECT_EQ(Find(42).OkOr(AlphaError::kSecond).status(), AlphaError::kSecond);
  EXPECT_EQ(Find(7).OkOr(AlphaError::kSecond).ValueOr(0), 2);
}

/*
 * Tests each way to empty and to fill an optional, in turn on one object.
 * - reset(), nullopt and {} empty it.
 * - emplace() and a value fill it, emplace() gives what it made.
 */
TEST(OptionalTest, ResetEmplaceAndAssign) {
  // = rather than braces: what is checked is that a value converts implicitly.
  // NOLINTNEXTLINE(house-braced-var-init): T-3, braces take explicit too
  optional<int> changed = 2;
  changed.reset();
  EXPECT_FALSE(changed.HasValue());
  EXPECT_EQ(changed.emplace(5), 5);
  EXPECT_EQ(changed, 5);
  changed = nullopt;
  EXPECT_EQ(changed, nullopt);
  changed = 6;
  changed = {};
  EXPECT_FALSE(changed.HasValue());
}

// Tests a chain whose second step finds a value, one whose second step finds
// none, and one that is empty from the start.
TEST(OptionalTest, AndThen) {
  auto const find_again{[](int index) { return Find(index); }};
  EXPECT_EQ(Find(1).AndThen(find_again), 1);
  EXPECT_EQ(Find(7).AndThen(find_again), nullopt);
  EXPECT_EQ(Find(42).AndThen(find_again), nullopt);
}

// Tests a value, which goes through the function, and an empty optional, which
// stays empty without a call.
TEST(OptionalTest, Map) {
  EXPECT_EQ(Find(7).Map([](int index) { return index * 10; }), 20);
  int calls{0};
  EXPECT_EQ(Find(42).Map([&calls](int) {
    ++calls;
    return 1;
  }),
            nullopt);
  EXPECT_EQ(calls, 0);
}

// Tests an empty optional, which takes the one the function makes, and a value,
// for which the function is not called.
TEST(OptionalTest, OrElse) {
  int calls{0};
  auto const three{[&calls] {
    ++calls;
    return optional<int>{3};
  }};
  EXPECT_EQ(Find(42).OrElse(three), 3);
  EXPECT_EQ(Find(7).OrElse(three), 2);
  EXPECT_EQ(calls, 1);
}

// Tests a fallback made by a function, which a value does not call, as making
// it may cost more than a fallback given ready.
TEST(OptionalTest, ValueOrElseCallsOnlyWhenEmpty) {
  int calls{0};
  auto const fallback{[&calls] {
    ++calls;
    return 9;
  }};
  EXPECT_EQ(Find(7).ValueOrElse(fallback), 2);
  EXPECT_EQ(calls, 0);
  EXPECT_EQ(Find(42).ValueOrElse(fallback), 9);
  EXPECT_EQ(calls, 1);
}

// Tests a function that sees the value and passes it on unchanged, and is not
// called for an empty optional.
TEST(OptionalTest, InspectLooksAtTheValue) {
  int seen{-1};
  auto const look{[&seen](int const& index) { seen = index; }};
  EXPECT_EQ(Find(7).Inspect(look), 2);
  EXPECT_EQ(seen, 2);
  seen = -1;
  EXPECT_EQ(Find(42).Inspect(look), nullopt);
  EXPECT_EQ(seen, -1);
}

// Tests a value that holds, one that does not and so is dropped, and an empty
// optional, which stays empty.
TEST(OptionalTest, FilterKeepsWhatHolds) {
  auto const even{[](int const& index) { return (index % 2) == 0; }};
  EXPECT_EQ(Find(7).Filter(even), 2);
  EXPECT_EQ(Find(1).Filter(even), nullopt);
  EXPECT_EQ(Find(42).Filter(even), nullopt);
}

// Tests a function that returns an optional of another type, a char of an int.
TEST(OptionalTest, AndThenMayChangeTheType) {
  auto const letter{
      [](int index) { return optional<char>{static_cast<char>('a' + index)}; }};
  EXPECT_EQ(Find(7).AndThen(letter), 'c');
}

// Tests * of a temporary, which gives a copy, not a reference into what ends
// with the statement.
TEST(OptionalTest, GivesTheValueOfATemporaryAsACopy) {
  static_assert(std::is_same_v<decltype(*optional<int>{4}), int>);

  EXPECT_EQ(*optional<int>{4}, 4);
}

}  // namespace
}  // namespace utl_test
