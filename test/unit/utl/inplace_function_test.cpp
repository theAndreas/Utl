// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// inplace_function: something to call, kept inside.

#include <gtest/gtest.h>
#include <utl/function_ref.h>
#include <utl/inplace_function.h>

#include <cstdint>
#include <type_traits>

#include "test/support/fixtures/unit/utl/inplace_function_fixture.h"

namespace utl_test {
namespace {

using utl::inplace_function;

// Tests at compile time that it is made empty, without a callable, and is
// copied and assigned as a value, unlike a function_ref.
TEST(InplaceFunctionTest, CopiesAndAssignsAsAValue) {
  static_assert(std::is_default_constructible_v<inplace_function<void()>>);
  static_assert(std::is_copy_constructible_v<inplace_function<void()>>);
  static_assert(std::is_copy_assignable_v<inplace_function<void()>>);
}

/*
 * Tests at compile time what it keeps: what can be called with Args and
 * returns what converts to R.
 * - a function by pointer and by reference, also of other argument and result
 *   types, and a function_ref: kept;
 * - no callable, a callable of fewer parameters or of no result: refused, as
 *   made and as assigned.
 */
TEST(InplaceFunctionTest, KeepsOnlyACallableOfMatchingTypes) {
  struct NotCallable {};

  static_assert(
      std::is_convertible_v<int (*)(int), inplace_function<int(int)>>);
  static_assert(
      std::is_convertible_v<int (&)(int), inplace_function<int(int)>>);
  static_assert(
      std::is_convertible_v<int (*)(int), inplace_function<int64_t(int16_t)>>);
  static_assert(std::is_convertible_v<utl::function_ref<int(int)>,
                                      inplace_function<int(int)>>);
  static_assert(!std::is_constructible_v<inplace_function<void()>, int>);
  static_assert(
      !std::is_constructible_v<inplace_function<void()>, NotCallable>);
  static_assert(!std::is_constructible_v<inplace_function<int()>, void (*)()>);
  static_assert(
      !std::is_constructible_v<inplace_function<int(int)>, int (*)()>);
  static_assert(!std::is_assignable_v<inplace_function<void()>&, NotCallable>);
}

// Tests each way to make one without a callable: by default, of nullptr and of
// a null function pointer, the last also in one of other types.
TEST(InplaceFunctionTest, IsEmptyWithoutACallable) {
  inplace_function<int(int)> const by_default;
  // = rather than braces: what is checked is that nullptr converts implicitly.
  // NOLINTNEXTLINE(house-braced-var-init): T-3, braces take explicit too
  inplace_function<int(int)> const of_null = nullptr;
  using Function = int (*)(int);
  Function const no_function{nullptr};
  inplace_function<int(int)> const of_null_pointer{no_function};
  // Of other types, which take a null pointer the same way.
  inplace_function<int64_t(int16_t)> const widened{no_function};
  inplace_function<void(int)> const dropped{no_function};
  EXPECT_FALSE(by_default);
  EXPECT_FALSE(of_null);
  EXPECT_FALSE(of_null_pointer);
  EXPECT_FALSE(widened);
  EXPECT_FALSE(dropped);
}

// Tests a call of an empty one, which calls nothing and returns R(), 0 for an
// int, and of an empty one of void.
TEST(InplaceFunctionTest, CallOfAnEmptyOneGivesTheDefault) {
  inplace_function<int(int)> const empty;
  EXPECT_EQ(empty(3), 0);
  inplace_function<void()> const nothing;
  nothing();  // does nothing
}

// Tests a function by name and by pointer, also kept in one of other types,
// whose argument and result convert, or whose result is dropped.
TEST(InplaceFunctionTest, CallsAFunction) {
  inplace_function<int(int)> const by_name{Twice};
  inplace_function<int(int)> const by_pointer{&Twice};
  inplace_function<int64_t(int16_t)> const widened{Twice};
  inplace_function<void(int)> const dropped{Twice};
  EXPECT_TRUE(by_name);
  EXPECT_EQ(by_name(3), 6);
  EXPECT_EQ(by_pointer(4), 8);
  EXPECT_EQ(widened(int16_t{21}), int64_t{42});
  dropped(1);
}

/*
 * Tests the lambda it keeps, which is a copy of its own:
 * - kept from a lambda gone when the inplace_function is returned: called;
 * - kept from a mutable lambda: the copy counts on, the original apart.
 */
TEST(InplaceFunctionTest, KeepsACopyOfTheLambda) {
  // Makes an inplace_function of a lambda that is gone when it returns: what
  // is kept must be a copy.
  auto const make_adder{[](int offset) -> inplace_function<int()> {
    int const base{Twice(5)};
    return [base, offset] { return base + offset; };
  }};
  inplace_function<int()> const adder{make_adder(5)};
  EXPECT_EQ(adder(), 15);  // the lambda and its captures are gone, the copy not

  int count{0};
  auto counter{[count]() mutable { return ++count; }};
  inplace_function<int()> const f{counter};
  EXPECT_EQ(f(), 1);
  EXPECT_EQ(f(), 2);        // the kept copy counts on, through a const one
  EXPECT_EQ(counter(), 1);  // the original is apart
}

// Tests a copy and an assignment of one that keeps a mutable lambda, each of
// which counts on its own, after the original is emptied.
TEST(InplaceFunctionTest, CopiesTheCallable) {
  int count{0};
  inplace_function<int()> original{[count]() mutable { return ++count; }};
  EXPECT_EQ(original(), 1);
  inplace_function<int()> const copy{original};
  inplace_function<int()> assigned;
  assigned = original;
  original = nullptr;  // the copies keep their own
  EXPECT_EQ(copy(), 2);
  EXPECT_EQ(copy(), 3);
  EXPECT_EQ(assigned(), 2);  // each counts on its own
}

// Tests a move by construction and one by assignment, after each of which the
// source is empty, not a moved-from callable.
TEST(InplaceFunctionTest, MovingLeavesTheSourceEmpty) {
  inplace_function<int(int)> source{Twice};
  inplace_function<int(int)> const moved{
      static_cast<inplace_function<int(int)>&&>(source)};
  EXPECT_EQ(moved(2), 4);
  EXPECT_FALSE(source);  // NOLINT(bugprone-use-after-move)

  inplace_function<int(int)> target;
  source = Twice;
  target = static_cast<inplace_function<int(int)>&&>(source);
  EXPECT_EQ(target(3), 6);
  EXPECT_FALSE(source);  // NOLINT(bugprone-use-after-move)
}

/*
 * Tests each kind of callable assigned in turn, and one assigned to itself:
 * - a lambda, nullptr and a function pointer: each replaces the one before;
 * - itself, copied and moved: it keeps its callable.
 */
TEST(InplaceFunctionTest, AssigningReplacesTheCallable) {
  inplace_function<int(int)> f{Twice};
  int const offset{Twice(1) - 1};
  f = [offset](int value) { return value + offset; };
  EXPECT_EQ(f(1), 2);
  f = nullptr;
  EXPECT_FALSE(f);
  f = &Twice;
  EXPECT_EQ(f(5), 10);
  inplace_function<int(int)> const& same{f};
  f = same;  // to itself
  EXPECT_EQ(f(5), 10);
  inplace_function<int(int)>& moved_same{f};
  f = static_cast<inplace_function<int(int)>&&>(moved_same);  // to itself
  EXPECT_EQ(f(5), 10);
}

// Counts how many are alive and how each came to be, so that a test sees
// every copy, move and destruction an inplace_function makes. Not trivially
// copyable, so it goes through the code that manages one.
struct Counted {
  static inline int alive{0};
  static inline int copies{0};
  static inline int moves{0};

  explicit Counted(int value_in) : value{value_in} { ++alive; }
  Counted(Counted const& other) : value{other.value} {
    ++alive;
    ++copies;
  }
  Counted(Counted&& other) noexcept : value{other.value} {
    other.value = -1;
    ++alive;
    ++moves;
  }
  Counted& operator=(Counted const&) = delete;
  Counted& operator=(Counted&&) = delete;
  ~Counted() { --alive; }

  int operator()() const { return value; }

  static void Clear() {
    alive = 0;
    copies = 0;
    moves = 0;
  }

  int value;
};

/*
 * Tests a callable that counts its copies, moves and destructions:
 * - kept, copied, moved: one alive for each, the moved-from one destroyed;
 * - emptied, assigned an empty one: destroyed; assigned a temporary: moved in;
 * - out of scope: each destroyed once.
 */
TEST(InplaceFunctionTest, ManagesACallableThatIsNotTriviallyCopyable) {
  Counted::Clear();
  {
    Counted const counted{7};
    inplace_function<int(), sizeof(Counted)> first{counted};
    EXPECT_EQ(Counted::alive, 2);
    EXPECT_EQ(Counted::copies, 1);
    EXPECT_EQ(first(), 7);

    inplace_function<int(), sizeof(Counted)> second{first};
    EXPECT_EQ(Counted::alive, 3);
    EXPECT_EQ(second(), 7);

    inplace_function<int(), sizeof(Counted)> third{
        static_cast<inplace_function<int(), sizeof(Counted)>&&>(first)};
    EXPECT_EQ(Counted::alive, 3);  // moved, and the moved-from one destroyed
    EXPECT_EQ(Counted::moves, 1);
    EXPECT_EQ(third(), 7);
    EXPECT_FALSE(first);  // NOLINT(bugprone-use-after-move)

    second = nullptr;
    EXPECT_EQ(Counted::alive, 2);
    third = second;  // empty over full: destroys
    EXPECT_EQ(Counted::alive, 1);
    second = Counted{9};  // moved in, the temporary gone
    EXPECT_EQ(second(), 9);
    EXPECT_EQ(Counted::alive, 2);
  }
  EXPECT_EQ(Counted::alive, 0);  // each destroyed once
}

// Tests a lambda of three captures of 8 bytes, more than the capacity by
// default, in one whose capacity is raised to hold them.
TEST(InplaceFunctionTest, TakesALargerCallableWithMoreCapacity) {
  int64_t const a{Twice(1) - 1};
  int64_t const b{Twice(1)};
  int64_t const c{Twice(1) + 1};
  inplace_function<int64_t(), 3 * sizeof(int64_t)> const sum{
      [a, b, c] { return a + b + c; }};
  EXPECT_EQ(sum(), 6);
}

// Tests a function_ref, which a callable is often handed in as, kept as any
// other callable.
TEST(InplaceFunctionTest, KeepsAFunctionRef) {
  auto const add_one{[](int value) { return value + 1; }};
  utl::function_ref<int(int)> const reference{add_one};
  inplace_function<int(int)> const kept{reference};
  EXPECT_EQ(kept(1), 2);
}

// Tests at compile time that its move, by construction and by assignment, is
// noexcept, so that a container moves one rather than copies it.
TEST(InplaceFunctionTest, MovesWithoutThrowing) {
  using Function = inplace_function<int(int)>;

  static_assert(std::is_nothrow_move_constructible_v<Function>);
  static_assert(std::is_nothrow_move_assignable_v<Function>);
}

}  // namespace
}  // namespace utl_test
