// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// reference_wrapper: a reference that copies.

#include <gtest/gtest.h>
#include <utl/array.h>
#include <utl/reference_wrapper.h>

#include <type_traits>
#include <utility>

#include "test/support/fixtures/unit/utl/reference_wrapper_fixture.h"

namespace utl_test {
namespace {

/*!
 * Test that a reference_wrapper is, where the compiler sees it, a pointer that
 * owns nothing: it is copied as one, and has no destructor of its own.
 */
TEST(ReferenceWrapperTest, IsAPointerThatOwnsNothing) {
  static_assert(sizeof(reference_wrapper<int>) == sizeof(int*));
  static_assert(std::is_trivially_copyable_v<reference_wrapper<int>>);
  static_assert(std::is_trivially_destructible_v<reference_wrapper<int>>);
}

/*!
 * Test that no reference_wrapper is made, where the compiler sees it, without
 * an object, nor of a temporary: not of the type, not of a derived one, and
 * not by ref() and cref().
 */
TEST(ReferenceWrapperTest, IsNeverNullNorOfATemporary) {
  static_assert(!std::is_default_constructible_v<reference_wrapper<int>>);
  static_assert(!std::is_constructible_v<reference_wrapper<int>, int>);
  static_assert(!std::is_constructible_v<reference_wrapper<int const>, int>);
  static_assert(!std::is_constructible_v<reference_wrapper<WrappedBase const>,
                                         WrappedDerived>);
  static_assert(!kRefTakes<int> && !kRefTakes<int const>);
  static_assert(!kCrefTakes<int> && !kCrefTakes<int const>);
  static_assert(kRefTakes<int&> && kCrefTakes<int&>);
}

/*!
 * Test that a reference_wrapper of an object with static storage, whose
 * address the compiler knows, is a constant.
 */
TEST(ReferenceWrapperTest, IsAConstantOfAnObjectWithStaticStorage) {
  static int target{0};
  constexpr reference_wrapper<int> kConstant{target};
  static_assert(&kConstant.get() == &target);
}

/*!
 * Test that the object is read and written through the wrapper, and that the
 * wrapper is handed to a function that takes an int&.
 */
TEST(ReferenceWrapperTest, RefersToItsObject) {
  // Takes an int&, to which a reference_wrapper<int> converts.
  auto const address_of{[](int& object) { return &object; }};
  int value{3};
  reference_wrapper<int> const wrapper{value};
  EXPECT_EQ(&wrapper.get(), &value);
  wrapper.get() = 4;
  EXPECT_EQ(value, 4);
  EXPECT_EQ(address_of(wrapper), &value);  // Passes as an int&
}

/*!
 * Test that a copy refers to the same object, and that an assignment binds
 * the wrapper to another object instead of writing to the first.
 */
TEST(ReferenceWrapperTest, CopiesAndRebinds) {
  int first{1};
  int second{2};
  // = rather than braces: what is checked is that an lvalue converts
  // implicitly.
  // NOLINTNEXTLINE(house-braced-var-init): T-3, braces take explicit too
  reference_wrapper<int> wrapper = first;
  reference_wrapper<int> const copy{wrapper};
  EXPECT_EQ(&copy.get(), &first);
  wrapper = second;
  EXPECT_EQ(&wrapper.get(), &second);
  EXPECT_EQ(first, 1);  // Assigning rebinds, it does not write
  EXPECT_EQ(&copy.get(), &first);
}

/*!
 * Test that a class that holds a reference_wrapper as its member changes the
 * object it refers to, and is copied and assigned as a T& member is not.
 *
 * - it changes the object it was made with
 * - a copy changes the same object
 * - assigned another, it changes that one, which a T& member would refuse
 */
TEST(ReferenceWrapperTest, AsAMember) {
  // A class that refers to an object another owns, the use it is made for.
  class Holder {
   public:
    explicit Holder(int& counter) : counter_{counter} {}
    void Increment() { ++counter_.get(); }
    [[nodiscard]] int const& counter() const { return counter_; }

   private:
    reference_wrapper<int> counter_;
  };

  int counter{0};
  int other{10};
  Holder holder{counter};
  holder.Increment();
  EXPECT_EQ(counter, 1);

  Holder copy{holder};  // Copyable, as a T& member would not be
  copy.Increment();
  EXPECT_EQ(counter, 2);

  copy = Holder{other};  // Assignable, as a T& member would not be
  copy.Increment();
  EXPECT_EQ(other, 11);
  EXPECT_EQ(&holder.counter(), &counter);
}

/*!
 * Test that a reference_wrapper has the conversions a pointer has, to a base
 * class and to const, of an object and of a wrapper, and, where the compiler
 * sees them, none further.
 */
TEST(ReferenceWrapperTest, ConvertsAsAPointer) {
  WrappedDerived derived;
  // = rather than braces: what is checked is that it converts implicitly.
  // NOLINTNEXTLINE(house-braced-var-init): T-3, braces take explicit too
  reference_wrapper<WrappedBase> const base = derived;
  EXPECT_EQ(&base.get(), &derived);
  // = rather than braces: what is checked is that it converts implicitly.
  // NOLINTNEXTLINE(house-braced-var-init): T-3, braces take explicit too
  reference_wrapper<WrappedBase const> const from_wrapper = utl::ref(derived);
  EXPECT_EQ(&from_wrapper.get(), &derived);

  int value{5};
  // = rather than braces: what is checked is that it converts implicitly.
  // NOLINTNEXTLINE(house-braced-var-init): T-3, braces take explicit too
  reference_wrapper<int const> const read_only = utl::ref(value);
  EXPECT_EQ(&read_only.get(), &value);

  // Converts as a pointer does, and no further.
  static_assert(std::is_convertible_v<reference_wrapper<int>,
                                      reference_wrapper<int const>>);
  static_assert(std::is_convertible_v<reference_wrapper<WrappedDerived>,
                                      reference_wrapper<WrappedBase>>);
  static_assert(!std::is_convertible_v<reference_wrapper<int const>,
                                       reference_wrapper<int>>);
  static_assert(!std::is_convertible_v<reference_wrapper<WrappedBase>,
                                       reference_wrapper<WrappedDerived>>);
  static_assert(!std::is_convertible_v<reference_wrapper<long>,  // NOLINT
                                       reference_wrapper<int>>);
}

/*!
 * Test that ref() and cref() of an object, and of a wrapper, give a wrapper of
 * the same object, not one of the wrapper.
 */
TEST(ReferenceWrapperTest, RefAndCref) {
  int value{7};
  auto const wrapper{utl::ref(value)};
  auto const read_only{utl::cref(value)};
  EXPECT_EQ(&wrapper.get(), &value);
  EXPECT_EQ(&read_only.get(), &value);
  EXPECT_EQ(&utl::ref(wrapper).get(), &value);
  EXPECT_EQ(&utl::cref(wrapper).get(), &value);

  /*
   * ref() and cref() take the type from the argument, and of a
   * reference_wrapper give one of the same object, not one of a
   * reference_wrapper.
   */
  static_assert(std::is_same_v<decltype(utl::ref(std::declval<int&>())),
                               reference_wrapper<int>>);
  static_assert(std::is_same_v<decltype(utl::cref(std::declval<int&>())),
                               reference_wrapper<int const>>);
  static_assert(std::is_same_v<decltype(utl::ref(
                                   std::declval<reference_wrapper<int>&>())),
                               reference_wrapper<int>>);
  static_assert(std::is_same_v<decltype(utl::cref(
                                   std::declval<reference_wrapper<int>&>())),
                               reference_wrapper<int const>>);
  static_assert(std::is_same_v<reference_wrapper<int>::type, int>);
}

/*!
 * Test that an array of wrappers, which an array of references cannot be,
 * changes through each element the object that element refers to.
 */
TEST(ReferenceWrapperTest, InAnArray) {
  int red{1};
  int green{2};
  utl::array<reference_wrapper<int>, 2> const leds{{red, green}};
  for (int& led : leds) {
    led *= 10;
  }
  EXPECT_EQ(red, 10);
  EXPECT_EQ(green, 20);
}

}  // namespace
}  // namespace utl_test
