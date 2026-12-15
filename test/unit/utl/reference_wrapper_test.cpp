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

using utl::reference_wrapper;

// Tests where the compiler sees it that it is a pointer, and nothing it owns:
// copied as one, without a destructor of its own.
TEST(ReferenceWrapperTest, IsAPointerThatOwnsNothing) {
  static_assert(sizeof(reference_wrapper<int>) == sizeof(int*));
  static_assert(std::is_trivially_copyable_v<reference_wrapper<int>>);
  static_assert(std::is_trivially_destructible_v<reference_wrapper<int>>);
}

// Whether ref() or cref() takes an argument of type T, so that the deleted
// overloads for an rvalue can be checked at compile time.
template <typename T, typename = void>
struct RefTakesImpl : std::false_type {};
template <typename T>
struct RefTakesImpl<T, std::void_t<decltype(utl::ref(std::declval<T>()))>>
    : std::true_type {};
template <typename T>
constexpr bool kRefTakes{RefTakesImpl<T>::value};

template <typename T, typename = void>
struct CrefTakesImpl : std::false_type {};
template <typename T>
struct CrefTakesImpl<T, std::void_t<decltype(utl::cref(std::declval<T>()))>>
    : std::true_type {};
template <typename T>
constexpr bool kCrefTakes{CrefTakesImpl<T>::value};

// Tests where the compiler sees it that none is made without an object, nor
// of a temporary: of the type, of a derived one, or by ref() and cref().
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

int constant_target{0};

// Tests a reference_wrapper of an object with static storage, whose address
// the compiler knows, so that the wrapper is a constant.
TEST(ReferenceWrapperTest, IsAConstantOfAnObjectWithStaticStorage) {
  constexpr reference_wrapper<int> kConstant{constant_target};
  static_assert(&kConstant.get() == &constant_target);
}

// Tests the object read and written through the wrapper, and the wrapper
// handed to a function that takes an int&.
TEST(ReferenceWrapperTest, RefersToItsObject) {
  // Takes an int&, to which a reference_wrapper<int> converts.
  auto const address_of{[](int& object) { return &object; }};
  int value{3};
  reference_wrapper<int> const wrapper{value};
  EXPECT_EQ(&wrapper.get(), &value);
  wrapper.get() = 4;
  EXPECT_EQ(value, 4);
  EXPECT_EQ(address_of(wrapper), &value);  // passes as an int&
}

// Tests a copy, which refers to the same object, and an assignment, which
// binds the wrapper to another object instead of writing to the first.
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
  EXPECT_EQ(first, 1);  // assigning rebinds, it does not write
  EXPECT_EQ(&copy.get(), &first);
}

/*
 * Tests a class that holds a reference_wrapper as its member:
 * - it changes the object it was made with;
 * - a copy changes the same object;
 * - assigned another, it changes that one, which a T& member would refuse.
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

  Holder copy{holder};  // copyable, as a T& member would not be
  copy.Increment();
  EXPECT_EQ(counter, 2);

  copy = Holder{other};  // assignable, as a T& member would not be
  copy.Increment();
  EXPECT_EQ(other, 11);
  EXPECT_EQ(&holder.counter(), &counter);
}

// Tests the conversions a pointer has, to a base class and to const, of an
// object and of a wrapper; and where the compiler sees them, none further.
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

// Tests ref() and cref() of an object, and of a wrapper, of which they give a
// wrapper of the same object, not one of the wrapper.
TEST(ReferenceWrapperTest, RefAndCref) {
  int value{7};
  auto const wrapper{utl::ref(value)};
  auto const read_only{utl::cref(value)};
  EXPECT_EQ(&wrapper.get(), &value);
  EXPECT_EQ(&read_only.get(), &value);
  EXPECT_EQ(&utl::ref(wrapper).get(), &value);
  EXPECT_EQ(&utl::cref(wrapper).get(), &value);

  // ref() and cref() take the type from the argument, and of a
  // reference_wrapper give one of the same object, not one of a
  // reference_wrapper.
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

// Tests an array of wrappers, which an array of references cannot be, each
// element changing the object it refers to.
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
