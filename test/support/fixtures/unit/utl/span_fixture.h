// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the tests of test/unit/utl/span_test.cpp share.

#ifndef UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_SPAN_FIXTURE_H_
#define UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_SPAN_FIXTURE_H_

#include <utl/index_error.h>
#include <utl/span.h>

namespace utl_test {

using utl::IndexError;
using utl::span;

inline int Sum(utl::span<int const> values) {
  int sum{0};
  for (int const value : values) {
    sum += value;
  }
  return sum;
}

}  // namespace utl_test

#endif  // UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_SPAN_FIXTURE_H_
