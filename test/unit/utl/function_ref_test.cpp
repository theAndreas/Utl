// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// function_ref: a reference to something to call.

#include <gtest/gtest.h>
#include <utl/constant_wrapper.h>
#include <utl/function_ref.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <type_traits>

#include "test/support/fixtures/unit/utl/function_ref_fixture.h"

namespace utl_test {
namespace {

/*!
 * Test that a function_ref is, where the compiler sees it, two pointers that
 * own nothing: it is copied as they are, and has no destructor of its own.
 */
TEST(FunctionRefTest, HoldsTwoPointersAndOwnsNothing) {
  static_assert(sizeof(function_ref<void()>) == (2 * sizeof(void*)));
  static_assert(std::is_trivially_copyable_v<function_ref<void()>>);
  static_assert(std::is_trivially_destructible_v<function_ref<void()>>);
}

/*!
 * Test that neither way to make a function_ref with nothing to call, by
 * default and of a null pointer, compiles, as a call must always find
 * something.
 */
TEST(FunctionRefTest, IsNeverEmpty) {
  static_assert(!std::is_default_constructible_v<function_ref<void()>>);
  static_assert(!std::is_constructible_v<function_ref<void()>, std::nullptr_t>);
}

/*!
 * Test that a function_ref binds, where the compiler sees it, what can be
 * called with its Args and returns what converts to its R, and nothing else.
 *
 * - a function by pointer and by reference, and an object: bound
 * - a function of other argument and result types, or of a dropped result:
 *   bound
 * - no callable, a callable of other arguments, of fewer parameters, of no
 *   result or of one that converts only explicitly: refused
 */
TEST(FunctionRefTest, BindsOnlyACallableOfMatchingTypes) {
  // Callable, but only with an int.
  struct TakesInt {
    // Never called: only its signature is asked for.
    [[maybe_unused]] void operator()(int /*value*/) const {}
  };

  // A result that converts to an R only explicitly.
  struct Explicit {
    // Never called: only whether an int converts is asked for.
    [[maybe_unused]] explicit Explicit(int /*value*/) {}
  };

  struct NotCallable {};

  static_assert(std::is_convertible_v<int (*)(int), function_ref<int(int)>>);
  static_assert(std::is_convertible_v<int (&)(int), function_ref<int(int)>>);
  static_assert(std::is_convertible_v<Overloaded&, function_ref<int()>>);
  static_assert(
      std::is_convertible_v<int (*)(int), function_ref<int64_t(int16_t)>>);
  static_assert(std::is_convertible_v<int (*)(int), function_ref<void(int)>>);
  static_assert(!std::is_constructible_v<function_ref<void()>, int>);
  static_assert(!std::is_constructible_v<function_ref<void()>, NotCallable>);
  static_assert(!std::is_constructible_v<function_ref<void()>, TakesInt>);
  static_assert(!std::is_constructible_v<function_ref<void(int*)>, TakesInt>);
  static_assert(!std::is_constructible_v<function_ref<int()>, void (*)()>);
  static_assert(!std::is_constructible_v<function_ref<Explicit()>, int (*)()>);
  static_assert(!std::is_constructible_v<function_ref<int(int)>, int (*)()>);
}

/*!
 * Test that a function_ref is assigned, where the compiler sees it, another
 * function_ref or a function, but no null pointer, and never a lambda or an
 * object, which would be gone before the next call.
 */
TEST(FunctionRefTest, IsAssignedOnlyAFunctionRefOrAFunction) {
  static_assert(
      std::is_assignable_v<function_ref<void()>&, function_ref<void()>>);
  static_assert(std::is_assignable_v<function_ref<void()>&, void (*)()>);
  static_assert(std::is_assignable_v<function_ref<void()>&, void (&)()>);
  static_assert(!std::is_assignable_v<function_ref<void()>&, std::nullptr_t>);
}

/*!
 * Test that a function_ref binds a lambda when it is made, but is never
 * assigned one, as a lambda written as the argument of the assignment would be
 * gone before the call.
 */
TEST(FunctionRefTest, BindsALambdaButIsNeverAssignedOne) {
  auto const nothing{[] {}};
  using Lambda = std::remove_const_t<decltype(nothing)>;
  static_assert(std::is_convertible_v<Lambda, function_ref<void()>>);
  static_assert(!std::is_assignable_v<function_ref<void()>&, Lambda>);
  static_assert(!std::is_assignable_v<function_ref<void()>&, Lambda&>);
  function_ref<void()> const f{nothing};
  f();
}

/*!
 * Test that a function_ref calls a function given by name and by pointer, and
 * one passed where a parameter takes a function_ref.
 */
TEST(FunctionRefTest, CallsAFunction) {
  function_ref<int(int)> const by_name{Twice};
  function_ref<int(int)> const by_pointer{&Twice};
  EXPECT_EQ(by_name(3), 6);
  EXPECT_EQ(by_pointer(4), 8);
  EXPECT_EQ(Sum(Twice), 12);
}

/*!
 * Test that a function of int bound to a function_ref of other types is called
 * with its argument and result converted, or with its result dropped.
 */
TEST(FunctionRefTest, CallsAFunctionOfOtherTypes) {
  function_ref<int64_t(int16_t)> const widened{Twice};
  EXPECT_EQ(widened(int16_t{21}), int64_t{42});
  function_ref<void(int)> const dropped{Twice};  // The result is dropped
  dropped(1);
}

/*!
 * Test that the call sees a capture changed after the lambda is bound, and that
 * a lambda written as the argument of a parameter is alive for the call.
 */
TEST(FunctionRefTest, CallsALambdaWithItsCaptures) {
  int offset{10};
  auto const add{[&offset](int value) { return value + offset; }};
  function_ref<int(int)> const f{add};
  EXPECT_EQ(f(1), 11);
  offset = 20;  // Seen, as the lambda is referred to, not copied
  EXPECT_EQ(f(1), 21);
  EXPECT_EQ(Sum([](int value) { return value * value; }), 14);
}

/*!
 * Test that the calls through a function_ref of a mutable lambda with a count
 * of its own and a call of the lambda itself count on alike.
 */
TEST(FunctionRefTest, RefersToTheObjectNotACopy) {
  int count{0};
  auto counter{[count]() mutable { return ++count; }};
  function_ref<int()> const f{counter};
  EXPECT_EQ(f(), 1);
  EXPECT_EQ(f(), 2);
  EXPECT_EQ(counter(), 3);  // The same object, counting on
}

/*!
 * Test that an object whose operator() is overloaded on const, so that the one
 * called tells how the object was bound, is called through the const one where
 * it is const, and through the other where it is not.
 */
TEST(FunctionRefTest, CallsConstOperatorOfAConstObject) {
  Overloaded mutable_object;
  Overloaded const const_object;
  function_ref<int()> const f{mutable_object};
  function_ref<int()> const g{const_object};
  EXPECT_EQ(f(), 1);
  EXPECT_EQ(g(), 2);
}

/*!
 * Test that an object whose unary & is deleted is bound all the same, as
 * binding it must not use that & to take its address.
 */
TEST(FunctionRefTest, TakesTheAddressPastAnOverloadedAmpersand) {
  // A callable that overloads unary &, which must not be taken for its
  // address.
  struct AddressHidden {
    int operator()() const { return 5; }
    // NOLINTNEXTLINE(google-runtime-operator)
    void operator&() const = delete;  // NOLINT(runtime/operator)
  };

  AddressHidden const hidden;
  function_ref<int()> const f{hidden};
  EXPECT_EQ(f(), 5);
}

/*!
 * Test that an argument by reference reaches the callable, which changes it,
 * and that one that can only be moved reaches it without a copy.
 */
TEST(FunctionRefTest, PassesArgumentsAsTaken) {
  auto const increment{[](int& value) { ++value; }};
  function_ref<void(int&)> const f{increment};
  int value{1};
  f(value);
  EXPECT_EQ(value, 2);

  // Moved through to the callable, never copied.
  auto const take{[](std::unique_ptr<int> owned) { return *owned; }};
  function_ref<int(std::unique_ptr<int>)> const g{take};
  EXPECT_EQ(g(std::make_unique<int>(7)), 7);
}

/*!
 * Test that through a callable that returns a reference the caller writes into
 * the object itself, not into a copy.
 */
TEST(FunctionRefTest, ReturnsAReference) {
  int target{1};
  auto const get{[&target]() -> int& { return target; }};
  function_ref<int&()> const f{get};
  f() = 5;
  EXPECT_EQ(target, 5);
  EXPECT_EQ(&f(), &target);
}

/*!
 * Test that a copy and two assignments each bind on their own.
 *
 * - a copy, then the original assigned a function: the copy calls the first
 * - assigned a function_ref of a lambda: the lambda is called
 */
TEST(FunctionRefTest, CopiesAndRebinds) {
  counted_calls = 0;
  function_ref<void()> f{DoesNothing};
  function_ref<void()> const copy{f};
  f = CountCall;  // A function, assigned by name
  f();
  copy();  // Still calls `DoesNothing()`
  EXPECT_EQ(counted_calls, 1);
  auto const twice{[] {
    CountCall();
    CountCall();
  }};
  f = function_ref<void()>(twice);
  f();
  EXPECT_EQ(counted_calls, 3);
}

/*!
 * Test that a member function is bound, where the compiler sees it, to an
 * lvalue or a pointer, never to a temporary, which would be gone before the
 * call.
 *
 * - a const object: only for a const member function
 * - an object of a derived class: bound as one of its base
 */
TEST(FunctionRefTest, BindsAMemberFunctionToAnLvalueOrAPointerOnly) {
  static_assert(
      std::is_constructible_v<function_ref<void()>, ToggleWrapper, Lamp&>);
  static_assert(
      std::is_constructible_v<function_ref<void()>, ToggleWrapper, Lamp*>);
  static_assert(
      !std::is_constructible_v<function_ref<void()>, ToggleWrapper, Lamp&&>);
  static_assert(!std::is_constructible_v<function_ref<void()>, ToggleWrapper,
                                         Lamp const&>);
  static_assert(
      std::is_constructible_v<function_ref<bool()>, IsOnWrapper, Lamp const&>);
  static_assert(
      std::is_constructible_v<function_ref<bool()>, IsOnWrapper, Lamp const*>);
  static_assert(std::is_constructible_v<function_ref<void()>, ToggleWrapper,
                                        DimmedLamp&>);
}

/*!
 * Test that a member function whose types do not match is refused, where the
 * compiler sees it, as any other callable.
 *
 * - of other arguments, of another result, on an object of another class
 * - a constant that is no function, with an object and without
 */
TEST(FunctionRefTest, BindsAMemberFunctionOfMatchingTypesOnly) {
  static_assert(
      !std::is_constructible_v<function_ref<void(int)>, ToggleWrapper, Lamp&>);
  static_assert(
      !std::is_constructible_v<function_ref<int()>, ToggleWrapper, Lamp&>);
  static_assert(
      !std::is_constructible_v<function_ref<void()>, ToggleWrapper, int&>);
  static_assert(!std::is_constructible_v<function_ref<void()>,
                                         decltype(UTL_CW(7)), Lamp&>);
  static_assert(
      !std::is_constructible_v<function_ref<void()>, decltype(UTL_CW(7))>);
}

/*!
 * Test that a pointer to a data member given as a constant is refused where the
 * compiler sees it, as a data member is read, not called.
 */
TEST(FunctionRefTest, NeverBindsADataMember) {
  struct Reading {
    int level{0};
  };

  static_assert(!std::is_convertible_v<decltype(UTL_CW(&Reading::level)),
                                       function_ref<int(Reading&)>>);
}

/*!
 * Test that a member function that changes its object is called on the object
 * bound, not on a copy, which the change shows.
 */
TEST(FunctionRefTest, CallsAMemberFunctionOfItsObject) {
  Lamp lamp;
  function_ref<void()> const toggle{UTL_CW(&Lamp::Toggle), lamp};
  function_ref<bool()> const is_on{UTL_CW(&Lamp::IsOn), lamp};
  toggle();
  EXPECT_TRUE(lamp.IsOn());  // The object itself, not a copy
  toggle();
  EXPECT_FALSE(is_on());
}

/*!
 * Test that a call through a pointer to the object does not see the pointer
 * pointed elsewhere after binding, as the pointer is kept, not where it is
 * stored.
 */
TEST(FunctionRefTest, CallsAMemberFunctionThroughAPointer) {
  Lamp lamp;
  Lamp* pointer{&lamp};
  function_ref<void()> const toggle{UTL_CW(&Lamp::Toggle), pointer};
  Lamp other;
  pointer = &other;  // The pointer was copied, not referred to
  toggle();
  EXPECT_TRUE(lamp.IsOn());
  EXPECT_FALSE(pointer->IsOn());  // `other`
}

/*!
 * Test that each overload of a member function overloaded on const, bound to an
 * object of its own constness, is the one called.
 */
TEST(FunctionRefTest, CallsTheConstMemberFunctionOfAConstObject) {
  Lamp lamp;
  Lamp const& const_lamp{lamp};
  function_ref<int()> const mutable_which{
      UTL_CW(static_cast<int (Lamp::*)()>(&Lamp::Which)), lamp};
  function_ref<int()> const const_which{
      UTL_CW(static_cast<int (Lamp::*)() const>(&Lamp::Which)), const_lamp};
  EXPECT_EQ(mutable_which(), 1);
  EXPECT_EQ(const_which(), 2);
}

/*!
 * Test that a member function is called with its argument and result converted,
 * or with its result dropped, and that one of a base class is bound to an
 * object of a derived one.
 */
TEST(FunctionRefTest, CallsAMemberFunctionOfOtherTypes) {
  Lamp lamp;
  lamp.Toggle();
  function_ref<int64_t(int16_t)> const brightness{UTL_CW(&Lamp::Brightness),
                                                  lamp};
  EXPECT_EQ(brightness(int16_t{100}), int64_t{100});
  function_ref<void()> const dropped{UTL_CW(&Lamp::IsOn), lamp};
  dropped();
  DimmedLamp dimmed;
  function_ref<void()> const of_base{UTL_CW(&Lamp::Toggle), dimmed};
  of_base();
  EXPECT_TRUE(dimmed.IsOn());
}

/*!
 * Test that a virtual member function bound through a reference and a pointer
 * to the base calls the override of the derived class.
 */
TEST(FunctionRefTest, CallsAVirtualMemberFunctionOfTheDerivedClass) {
  // A virtual member function, which a pointer to a member calls through the
  // vtable. No move of its own: a move is its copy.
  class Shape {  // NOLINT(cppcoreguidelines-special-member-functions)
   public:
    Shape() = default;
    Shape(Shape const&) = default;
    Shape& operator=(Shape const&) = default;
    virtual ~Shape() = default;
    [[nodiscard]] virtual int Corners() const { return 0; }
  };

  class Square : public Shape {
   public:
    [[nodiscard]] int Corners() const override { return 4; }
  };

  Square const square;
  Shape const& shape{square};
  function_ref<int()> const of_reference{UTL_CW(&Shape::Corners), shape};
  function_ref<int()> const of_pointer{UTL_CW(&Shape::Corners), &shape};
  EXPECT_EQ(of_reference(), 4);
  EXPECT_EQ(of_pointer(), 4);
}

/*!
 * Test that a member function given without an object takes its object as the
 * first argument.
 *
 * - where the compiler sees it: of a reference or a pointer, never without one
 * - called on two objects, by reference and by pointer: each toggled
 */
TEST(FunctionRefTest, CallsAMemberFunctionOnTheFirstArgument) {
  static_assert(
      std::is_convertible_v<ToggleWrapper, function_ref<void(Lamp&)>>);
  static_assert(
      std::is_convertible_v<ToggleWrapper, function_ref<void(Lamp*)>>);
  static_assert(!std::is_convertible_v<ToggleWrapper, function_ref<void()>>);
  Lamp first;
  Lamp second;
  function_ref<void(Lamp&)> const toggle{UTL_CW(&Lamp::Toggle)};
  function_ref<void(Lamp*)> const toggle_pointed{UTL_CW(&Lamp::Toggle)};
  toggle(first);
  toggle_pointed(&second);
  EXPECT_TRUE(first.IsOn());
  EXPECT_TRUE(second.IsOn());
}

/*!
 * Test that a function, not a member, is bound to an object, and to a null
 * pointer, which a function may take where a member function may not.
 */
TEST(FunctionRefTest, BindsAnObjectToAFunctionThatTakesItFirst) {
  Lamp lamp;
  lamp.Toggle();
  function_ref<int(int)> const scaled{UTL_CW(Scaled), lamp};
  EXPECT_EQ(scaled(100), 50);
  EXPECT_EQ(Sum(scaled), 2);  // 0 + 1 + 1
  // A pointer that a function, not a member function, takes may be null.
  Lamp const* const none{nullptr};
  function_ref<int()> const count{UTL_CW(CountLamp), none};
  EXPECT_EQ(count(), -1);
}

/*!
 * Test that a function given as a constant, which binds nothing, is called from
 * a variable and where a parameter takes a function_ref.
 */
TEST(FunctionRefTest, CallsAFunctionGivenAsAConstant) {
  function_ref<int(int)> const twice{UTL_CW(Twice)};
  EXPECT_EQ(twice(5), 10);
  EXPECT_EQ(Sum(UTL_CW(Twice)), 12);
  // An object, not the declaration of a function, as UTL_CW() gives braces.
  function_ref<int(int)> const in_parentheses{UTL_CW(Twice)};
  EXPECT_EQ(in_parentheses(1), 2);
}

/*!
 * Test that a constant that is no pointer, a reference to a function, is
 * called: it is never null, and there is no null of its type to compare it
 * with.
 */
TEST(FunctionRefTest, CallsAFunctionGivenAsAConstantReference) {
  using Function = int(int);
  static constexpr Function& kTwice{Twice};
  function_ref<int(int)> const twice{UTL_CW(kTwice)};

  EXPECT_EQ(twice(4), 8);
}

/*!
 * Test that a member function of a class with external linkage, which the
 * compiler must not take for null, is called through each way of binding one.
 */
TEST(FunctionRefTest, BindsAMemberFunctionOfAClassOutsideAnUnnamedNamespace) {
  Relay relay;
  function_ref<void()> const close{UTL_CW(&Relay::Close), relay};
  function_ref<bool()> const is_closed{UTL_CW(&Relay::IsClosed), &relay};
  function_ref<bool(Relay const&)> const is_closed_of{UTL_CW(&Relay::IsClosed)};

  close();

  EXPECT_TRUE(is_closed());
  EXPECT_TRUE(is_closed_of(relay));
}

/*!
 * Test that a constexpr function_ref is made of a member function bound to an
 * object of static storage, whose address is a constant, and of a function
 * alone.
 */
TEST(FunctionRefTest, IsAConstantOfAMemberFunctionAndAnObject) {
  static Lamp lamp;
  static constexpr function_ref<void()> kToggle{UTL_CW(&Lamp::Toggle), lamp};
  static constexpr function_ref<int(int)> kTwice{UTL_CW(Twice)};
  // Off again, as the lamp outlives the test and a second run finds it on
  // (TS-17).
  lamp = Lamp{};
  kToggle();
  EXPECT_TRUE(lamp.IsOn());
  EXPECT_EQ(kTwice(2), 4);
}

/*!
 * Test that a constexpr function_ref is made of an object of static storage,
 * the only kind whose address is a constant.
 */
TEST(FunctionRefTest, IsAConstantOfAnObjectWithStaticStorage) {
  static constexpr Overloaded kObject{};
  constexpr function_ref<int()> kF{kObject};
  EXPECT_EQ(kF(), 2);
}

}  // namespace
}  // namespace utl_test
