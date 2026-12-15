// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the tests of test/unit/utl/result_reference_test.cpp share.

#ifndef UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_RESULT_REFERENCE_FIXTURE_H_
#define UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_RESULT_REFERENCE_FIXTURE_H_

#include <utl/array.h>
#include <utl/result.h>

#include <cstddef>

#include "test/support/beta_error.h"

namespace utl_test {

// Returns the element of `values` at `index`, or BetaError::kFirst.
inline utl::Result<int&> Get(utl::array<int, 3>& values, size_t index) {
  if (index >= values.size()) {
    return BetaError::kFirst;
  }
  return values[index];
}

}  // namespace utl_test

#endif  // UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_RESULT_REFERENCE_FIXTURE_H_
