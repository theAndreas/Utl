// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the tests of test/unit/utl/function_ref_test.cpp share.

#ifndef UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_FUNCTION_REF_FIXTURE_H_
#define UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_FUNCTION_REF_FIXTURE_H_

#include <utl/constant_wrapper.h>
#include <utl/function_ref.h>

namespace utl_test {

using utl::function_ref;

inline int Twice(int value) { return 2 * value; }

// Calls f once per value, the use it is made for: a parameter, which takes a
// function, a lambda or an object without being a template.
inline int Sum(utl::function_ref<int(int)> f) {
  int sum{0};
  for (int value{1}; value <= 3; ++value) {
    sum += f(value);
  }
  return sum;
}

// Which operator() is called tells whether f was const.
struct Overloaded {
  int operator()() { return 1; }
  int operator()() const { return 2; }
};

// A class with member functions to bind: const and not, of other types, and
// one overloaded on const.
class Lamp {
 public:
  void Toggle() { on_ = !on_; }
  [[nodiscard]] bool IsOn() const { return on_; }
  [[nodiscard]] int Brightness(int scale) const { return on_ ? scale : 0; }
  // Which one was called: the one not const switches the lamp on.
  int Which() {
    on_ = true;
    return 1;
  }
  [[nodiscard]] int Which() const { return on_ ? 2 : -2; }

 private:
  bool on_{false};
};

class DimmedLamp : public Lamp {};

/*
 * A class outside an unnamed namespace, as a sketch declares one: the address
 * of its member function has external linkage, which a compiler that takes
 * address 0 as valid, as avr-gcc, or GCC under -fsanitize=null, does not know
 * to be other than null when it compiles.
 */
class Relay {
 public:
  void Close() { closed_ = true; }
  [[nodiscard]] bool IsClosed() const { return closed_; }

 private:
  bool closed_{false};
};

using ToggleWrapper = decltype(UTL_CW(&Lamp::Toggle));
using IsOnWrapper = decltype(UTL_CW(&Lamp::IsOn));

inline void DoesNothing() {}

// How often CountCall() was called; a test that reads it sets it to 0 first.
inline int counted_calls{0};
inline void CountCall() { ++counted_calls; }

// A function that takes its object first, as a member function would.
inline int Scaled(Lamp const& lamp, int scale) {
  return lamp.Brightness(scale) / 2;
}
inline int CountLamp(Lamp const* lamp) { return (lamp == nullptr) ? -1 : 1; }

}  // namespace utl_test

#endif  // UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_FUNCTION_REF_FIXTURE_H_
