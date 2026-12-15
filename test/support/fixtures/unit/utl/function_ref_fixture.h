// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the tests of test/unit/utl/function_ref_test.cpp share.

#ifndef UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_FUNCTION_REF_FIXTURE_H_
#define UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_FUNCTION_REF_FIXTURE_H_

#include <utl/function_ref.h>

namespace utl_test {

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

}  // namespace utl_test

#endif  // UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_FUNCTION_REF_FIXTURE_H_
