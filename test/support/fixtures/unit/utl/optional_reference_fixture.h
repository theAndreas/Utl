// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the tests of test/unit/utl/optional_reference_test.cpp share.

#ifndef UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_OPTIONAL_REFERENCE_FIXTURE_H_
#define UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_OPTIONAL_REFERENCE_FIXTURE_H_

#include <utl/array.h>
#include <utl/optional.h>

namespace utl_test {

struct Base {
  int id{0};
};
struct Derived : Base {};

// A T without a default constructor, which an optional<T> could not hold.
class Led {
 public:
  explicit Led(int pin) : pin_{pin} {}
  void On() { on_ = true; }
  [[nodiscard]] int pin() const { return pin_; }
  [[nodiscard]] bool on() const { return on_; }

 private:
  int pin_;
  bool on_{false};
};

// Returns the element of `values` equal to `value`, or none.
inline utl::optional<int&> Find(utl::array<int, 3>& values, int value) {
  for (int& element : values) {
    if (element == value) {
      return element;
    }
  }
  return utl::nullopt;
}

}  // namespace utl_test

#endif  // UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_OPTIONAL_REFERENCE_FIXTURE_H_
