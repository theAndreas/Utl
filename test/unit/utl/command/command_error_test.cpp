// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// CommandError: the errors of the protocol, by the codes they are sent as.

#include <gtest/gtest.h>
#include <utl/command/command_error.h>
#include <utl/utility.h>

namespace utl_test {
namespace {

using utl::CommandError;
using utl::to_underlying;

// Tests the codes as the compiler sees them, which the other end of the line
// knows by number, so that none may move.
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

// Tests the first code of an application's own, right behind the last of the
// protocol.
TEST(CommandErrorTest, LeavesTheCodesFromSixToAnApplication) {
  static_assert(utl::kFirstOwnCommandError == 6, "the first code of its own");
}

}  // namespace
}  // namespace utl_test
