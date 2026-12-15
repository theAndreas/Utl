// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// constant_wrapper and UTL_CW(): a value as a type.

#include <gtest/gtest.h>
#include <utl/constant_wrapper.h>

#include <cstdint>
#include <type_traits>

#include "test/support/fixtures/unit/utl/constant_wrapper_fixture.h"

namespace utl_test {
namespace {

// Tests the wrapper as an object: empty and trivially copyable, so that there
// is nothing to store or pass.
TEST(ConstantWrapperTest, HasNothingToStoreOrPass) {
  static_assert(std::is_empty_v<utl::constant_wrapper<int, 1>>);
  static_assert(std::is_trivially_copyable_v<utl::constant_wrapper<int, 1>>);
}

// Tests a literal and a constant: the value and its type come from what
// UTL_CW() is given.
TEST(ConstantWrapperTest, TakesTheValueAndTheTypeOfItsArgument) {
  static_assert(decltype(UTL_CW(7))::value == 7);
  static_assert(std::is_same_v<decltype(UTL_CW(7))::value_type, int>);
  static_assert(std::is_same_v<decltype(UTL_CW(7))::type, decltype(UTL_CW(7))>);
  // A constant without its const.
  static_assert(std::is_same_v<decltype(UTL_CW(kAnswer)),
                               utl::constant_wrapper<uint8_t, 42>>);
}

// Tests a function and a member function, the values a callable such as
// function_ref takes from a wrapper.
TEST(ConstantWrapperTest, TakesAFunctionAsAPointer) {
  // A function, by name or with &: a pointer to it either way.
  static_assert(std::is_same_v<decltype(UTL_CW(Twice)),
                               utl::constant_wrapper<int (*)(int), &Twice>>);
  static_assert(
      std::is_same_v<decltype(UTL_CW(&Twice)), decltype(UTL_CW(Twice))>);
  // A member function.
  static_assert(std::is_same_v<
                decltype(UTL_CW(&Counter::Next)),
                utl::constant_wrapper<int (Counter::*)(), &Counter::Next>>);
}

template <typename A, typename B>
struct Pair {
  static int First() { return 1; }
};

// Tests an argument with a comma outside parentheses, which the preprocessor
// would split into two arguments of the macro.
TEST(ConstantWrapperTest, TakesAnArgumentWithCommas) {
  static_assert(decltype(UTL_CW(&Pair<int, char>::First))::value ==
                &Pair<int, char>::First);
}

/*
 * Tests the value at run time:
 * - a function called through it gives its result;
 * - a member function called through it on an object changes that object;
 * - a constant is an object, with the address of the wrapper's own value.
 */
TEST(ConstantWrapperTest, GivesItsValue) {
  EXPECT_EQ(decltype(UTL_CW(Twice))::value(4), 8);
  Counter counter;
  EXPECT_EQ((counter.*decltype(UTL_CW(&Counter::Next))::value)(), 1);
  // Its value as an object, which needs the definition outside the class.
  uint8_t const& answer{decltype(UTL_CW(kAnswer))::value};
  EXPECT_EQ(answer, 42);
  EXPECT_EQ(&answer, &decltype(UTL_CW(kAnswer))::value);
}

}  // namespace
}  // namespace utl_test
