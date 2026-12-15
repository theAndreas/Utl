// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the tests of test/unit/utl/result_test.cpp share.

#ifndef UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_RESULT_FIXTURE_H_
#define UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_RESULT_FIXTURE_H_

#include <utl/result.h>

#include "test/support/beta_error.h"

namespace utl_test {

// Returns `code` for an index below 3, or BetaError::kFirst.
inline utl::Result<int> Get(int index) {
  if (index >= 3) {
    return BetaError::kFirst;
  }
  return index * 10;
}

}  // namespace utl_test

#endif  // UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_RESULT_FIXTURE_H_
