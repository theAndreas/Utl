// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the tests of test/unit/utl/inplace_function_test.cpp share.

#ifndef UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_INPLACE_FUNCTION_FIXTURE_H_
#define UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_INPLACE_FUNCTION_FIXTURE_H_

#include <utl/inplace_function.h>

namespace utl_test {

using utl::inplace_function;

inline int Twice(int value) { return 2 * value; }

/*
 * Counts how many are alive and how each came to be, so that a test sees
 * every copy, move and destruction an inplace_function makes. Not trivially
 * copyable, so it goes through the code that manages one.
 */
struct CountedCallable {
  static inline int alive{0};
  static inline int copies{0};
  static inline int moves{0};

  explicit CountedCallable(int value_in) : value{value_in} { ++alive; }
  CountedCallable(CountedCallable const& other) : value{other.value} {
    ++alive;
    ++copies;
  }
  CountedCallable(CountedCallable&& other) noexcept : value{other.value} {
    other.value = -1;
    ++alive;
    ++moves;
  }
  CountedCallable& operator=(CountedCallable const&) = delete;
  CountedCallable& operator=(CountedCallable&&) = delete;
  ~CountedCallable() { --alive; }

  int operator()() const { return value; }

  static void Clear() {
    alive = 0;
    copies = 0;
    moves = 0;
  }

  int value;
};

}  // namespace utl_test

#endif  // UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_INPLACE_FUNCTION_FIXTURE_H_
