// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the tests of test/unit/utl/status_test.cpp share.

#ifndef UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_STATUS_FIXTURE_H_
#define UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_STATUS_FIXTURE_H_

#include <utl/error.h>
#include <utl/result.h>
#include <utl/status.h>

#include "test/support/alpha_error.h"
#include "test/support/beta_error.h"

namespace utl_test {

using utl::Error;
using utl::Result;
using utl::Status;

// A function that fails, as SetText() of a sketch may, with a Status, and one
// that fails with a Result<void>, for a test to drop what they return.
inline Status StatusToDrop() { return AlphaError::kFirst; }
inline Result<void> ResultOfVoidToDrop() { return BetaError::kFirst; }

}  // namespace utl_test

#endif  // UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_STATUS_FIXTURE_H_
