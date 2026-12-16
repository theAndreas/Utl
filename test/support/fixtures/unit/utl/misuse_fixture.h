// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the tests of test/unit/utl/misuse_test.cpp share.

#ifndef UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_MISUSE_FIXTURE_H_
#define UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_MISUSE_FIXTURE_H_

#include <gtest/gtest.h>
// For UTL_CHECK_ACCESS, which only #if reads: include-cleaner takes that for
// no use.
#include <utl/config.h>  // IWYU pragma: keep
#include <utl/misuse.h>

#include <cstddef>
#include <string>

#include "test/support/string_print.h"

// What only the checks with the switch on use.
#if UTL_CHECK_ACCESS
#include <Arduino.h>
#endif

namespace utl_test {

using utl::Misuse;

inline std::string Printed(Misuse misuse) {
  StringPrint out;
  size_t const count{utl::PrintMisuse(out, misuse)};
  EXPECT_EQ(count, out.text.size());
  return out.text;
}

#if UTL_CHECK_ACCESS
// A member function to bind to a pointer.
struct Switch {
  void Flip() { on = !on; }
  bool on{false};
};

// What the default report printed for one misuse.
template <typename F>
std::string Reported(F misuse) {
  Serial.output.clear();
  misuse();
  return Serial.output;
}

// A function that takes a pointer to a Switch, to bind as a member function is
// bound.
inline void FlipIfAny(Switch* pointer) {
  if (pointer != nullptr) {
    pointer->Flip();
  }
}
#endif

}  // namespace utl_test

#endif  // UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_MISUSE_FIXTURE_H_
