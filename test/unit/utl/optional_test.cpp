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

/*!
 * Test that an optional found and one not each compare with nullopt, with
 * another optional and with a value as what it holds.
 */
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

/*!
 * Test that the member -> and * of an optional that holds a struct read and
 * write it, through a const reference as well.
 */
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

/*!
 * Test that value() of an empty optional gives OptionalError::kEmpty where a
 * standard one throws, and that ValueOr() gives the fallback instead.
 */
TEST(OptionalTest, ValueReturnsAResult) {
  EXPECT_EQ(Find(7).value().ValueOr(0), 2);
  EXPECT_EQ(Find(42).value().status(), utl::OptionalError::kEmpty);
  EXPECT_EQ(Find(7).ValueOr(9), 2);
  EXPECT_EQ(Find(42).ValueOr(9), 9);
}

/*!
 * Test that an empty optional is made a Result of the error the caller names,
 * and that the Result of one that holds a value holds it.
 */
TEST(OptionalTest, OkOrGivesYourError) {
  EXPECT_EQ(Find(42).OkOr(AlphaError::kSecond).status(), AlphaError::kSecond);
  EXPECT_EQ(Find(7).OkOr(AlphaError::kSecond).ValueOr(0), 2);
}

/*!
 * Test that an optional is emptied and filled in each way, in turn on one
 * object.
 *
 * - reset(), nullopt and {} empty it
 * - emplace() and a value fill it, emplace() gives what it made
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

/*!
 * Test that a chain whose second step finds a value gives it, and that one
 * whose second step finds none, and one that is empty from the start, give
 * none.
 */
TEST(OptionalTest, AndThen) {
  auto const find_again{[](int index) { return Find(index); }};
  EXPECT_EQ(Find(1).AndThen(find_again), 1);
  EXPECT_EQ(Find(7).AndThen(find_again), nullopt);
  EXPECT_EQ(Find(42).AndThen(find_again), nullopt);
}

/*!
 * Test that a value goes through the function, and that an empty optional
 * stays empty without a call.
 */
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

/*!
 * Test that an empty optional takes the one the function makes, and that the
 * function is not called for a value.
 */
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

/*!
 * Test that a fallback made by a function is not called for a value, as
 * making it may cost more than a fallback given ready.
 */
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

/*!
 * Test that the function sees the value and passes it on unchanged, and is
 * not called for an empty optional.
 */
TEST(OptionalTest, InspectLooksAtTheValue) {
  int seen{-1};
  auto const look{[&seen](int const& index) { seen = index; }};
  EXPECT_EQ(Find(7).Inspect(look), 2);
  EXPECT_EQ(seen, 2);
  seen = -1;
  EXPECT_EQ(Find(42).Inspect(look), nullopt);
  EXPECT_EQ(seen, -1);
}

/*!
 * Test that a value that holds is kept, that one that does not is dropped,
 * and that an empty optional stays empty.
 */
TEST(OptionalTest, FilterKeepsWhatHolds) {
  auto const even{[](int const& index) { return (index % 2) == 0; }};
  EXPECT_EQ(Find(7).Filter(even), 2);
  EXPECT_EQ(Find(1).Filter(even), nullopt);
  EXPECT_EQ(Find(42).Filter(even), nullopt);
}

/*!
 * Test that the function may return an optional of another type, a char of
 * an int.
 */
TEST(OptionalTest, AndThenMayChangeTheType) {
  auto const letter{
      [](int index) { return optional<char>{static_cast<char>('a' + index)}; }};
  EXPECT_EQ(Find(7).AndThen(letter), 'c');
}

/*!
 * Test that * of a temporary gives a copy, not a reference into what ends
 * with the statement.
 */
TEST(OptionalTest, GivesTheValueOfATemporaryAsACopy) {
  static_assert(std::is_same_v<decltype(*optional<int>{4}), int>);

  EXPECT_EQ(*optional<int>{4}, 4);
}

}  // namespace
}  // namespace utl_test
