// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Discard: a result that must not be ignored, dropped on purpose.

#include <gtest/gtest.h>
#include <utl/attributes.h>

#include "test/support/fixtures/unit/utl/attributes_fixture.h"

namespace utl_test {
namespace {

/*!
 * Test that Discard() drops the result and not the call. That it silences the
 * warning is checked by the build itself, with warnings as errors under
 * `make check`.
 */
TEST(DiscardTest, LeavesTheCallItsEffect) {
  Sender sender;

  utl::Discard(sender.Send());

  EXPECT_TRUE(sender.sent());
}

}  // namespace
}  // namespace utl_test
