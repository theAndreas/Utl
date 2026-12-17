// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// CommandError: the errors of the protocol, by the codes they are sent as.

#include <gtest/gtest.h>
#include <utl/command/command_error.h>

#include "test/support/fixtures/unit/utl/command/command_error_fixture.h"

namespace utl_test {
namespace {

/*!
 * Test that each error of the protocol keeps its code, checked where the
 * compiler computes it, as the other end of the line knows the errors by
 * number, so that none may move.
 */
TEST(CommandErrorTest, HasTheCodesOfTheProtocol) {
  static_assert(to_underlying(CommandError::kLineTooLong) == 1,
                "a code of the protocol");
  static_assert(to_underlying(CommandError::kUnknownCommand) == 2,
                "a code of the protocol");
  static_assert(to_underlying(CommandError::kUnknownOption) == 3,
                "a code of the protocol");
  static_assert(to_underlying(CommandError::kOutOfRange) == 4,
                "a code of the protocol");
  static_assert(to_underlying(CommandError::kNoValue) == 5,
                "a code of the protocol");
}

/*!
 * Test that no error is code 0, below every error of the protocol, as a
 * command that carries something out answers it.
 */
TEST(CommandErrorTest, HasCodeZeroForNoError) {
  static_assert(to_underlying(CommandError::kNone) == 0, "no error");
}

/*!
 * Test that the first code of an application's own is 6, right behind the
 * last of the protocol.
 */
TEST(CommandErrorTest, LeavesTheCodesFromSixToAnApplication) {
  static_assert(utl::kFirstOwnCommandError == 6, "the first code of its own");
}

}  // namespace
}  // namespace utl_test
