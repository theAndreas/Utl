// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the tests of test/unit/utl/misuse_test.cpp share.

#ifndef UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_MISUSE_FIXTURE_H_
#define UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_MISUSE_FIXTURE_H_

// For UTL_CHECK_ACCESS, which only #if reads: include-cleaner takes that for
// no use.
#include <utl/config.h>  // IWYU pragma: keep

// What only the checks with the switch on use.
#if UTL_CHECK_ACCESS
#include <Arduino.h>

#include <string>

namespace utl_test {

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

}  // namespace utl_test
#endif

#endif  // UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_MISUSE_FIXTURE_H_
