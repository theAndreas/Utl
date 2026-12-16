// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// ReadCommand(): the number of a command and its options, from a line.

#include <gtest/gtest.h>
#include <stdint.h>
#include <utl/string_view.h>

#include <string>

#include "test/support/fixtures/unit/utl/command/read_command_fixture.h"

namespace utl_test {
namespace {

/*!
 * Test that of a command with two options both the number and the options are
 * read, the options keeping the space in front of them.
 */
TEST(ReadCommandTest, ReadsTheNumberAndTheOptions) {
  Command const command{ReadCommand(string_view{"9 -A3 -M1"}, kLast)};

  EXPECT_EQ(command.number, 9);
  EXPECT_EQ(Text(command.options), " -A3 -M1");
}

/*!
 * Test that a line of the number alone, of two digits, with no space for
 * options to start at, is read as a command without options.
 */
TEST(ReadCommandTest, ReadsACommandWithoutOptions) {
  Command const command{ReadCommand(string_view{"12"}, kLast)};

  EXPECT_EQ(command.number, 12);
  EXPECT_EQ(Text(command.options), "");
}

/*!
 * Test that the number of the last command is still read as one.
 */
TEST(ReadCommandTest, ReadsTheLastCommand) {
  Command const command{ReadCommand(string_view{"12 -A"}, kLast)};

  EXPECT_EQ(command.number, 12);
}

/*!
 * Test that the number one beyond the last command is read as no command.
 */
TEST(ReadCommandTest, ReadsNoCommandBeyondTheLast) {
  Command const command{ReadCommand(string_view{"13 -A"}, kLast)};

  EXPECT_EQ(command.number, kNoCommand);
}

/*!
 * Test that 65537, beyond a word, is no command, as wrapped around in a byte
 * or a word it would be command 1.
 */
TEST(ReadCommandTest, ReadsNoCommandOfManyDigits) {
  Command const command{ReadCommand(string_view{"65537"}, 255)};

  EXPECT_EQ(command.number, kNoCommand);
}

/*!
 * Test that 256, one beyond a byte, is no command for a last command of 255,
 * so that only the range of a byte refuses it.
 */
TEST(ReadCommandTest, ReadsNoCommandOneBeyondAByte) {
  Command const command{ReadCommand(string_view{"256"}, 255)};

  EXPECT_EQ(command.number, kNoCommand);
}

/*!
 * Test that a last number of 0, for a sketch that has no command at all,
 * reads no command.
 */
TEST(ReadCommandTest, ReadsNoCommandWhereThereIsNone) {
  Command const command{ReadCommand(string_view{"1 -A3"}, 0)};

  EXPECT_EQ(command.number, kNoCommand);
}

/*!
 * Test that 255 is read where it is the last command, as the greatest number
 * a byte holds.
 */
TEST(ReadCommandTest, ReadsTheGreatestCommand) {
  Command const command{ReadCommand(string_view{"255"}, 255)};

  EXPECT_EQ(command.number, 255);
}

/*!
 * Test that 0 is read as no command, as it stands for none, so that no
 * command can have it.
 */
TEST(ReadCommandTest, ReadsZeroAsNoCommand) {
  Command const command{ReadCommand(string_view{"0"}, kLast)};

  EXPECT_EQ(command.number, kNoCommand);
}

/*!
 * Test that zeros in front of a number do not make it another.
 */
TEST(ReadCommandTest, ReadsLeadingZeros) {
  Command const command{ReadCommand(string_view{"0009"}, kLast)};

  EXPECT_EQ(command.number, 9);
}

/*!
 * Test that a line that starts with a char other than a digit is no command,
 * though a number follows.
 */
TEST(ReadCommandTest, ReadsNoCommandFromALineWithoutDigits) {
  Command const command{ReadCommand(string_view{"x 9"}, kLast)};

  EXPECT_EQ(command.number, kNoCommand);
}

/*!
 * Test that an empty line, as Enter alone sends, has neither a number nor
 * options.
 */
TEST(ReadCommandTest, ReadsNoCommandFromAnEmptyLine) {
  Command const command{ReadCommand(string_view{}, kLast)};

  EXPECT_EQ(command.number, kNoCommand);
  EXPECT_EQ(Text(command.options), "");
}

/*!
 * Test that a char right behind the digits ends the number, and is skipped
 * up to the first space.
 */
TEST(ReadCommandTest, StopsTheNumberAtTheFirstCharNoDigit) {
  Command const command{ReadCommand(string_view{"9x -A3"}, kLast)};

  EXPECT_EQ(command.number, 9);
  EXPECT_EQ(Text(command.options), " -A3");
}

/*!
 * Test that an option right behind the number, without a space, is no
 * option.
 */
TEST(ReadCommandTest, TakesTheOptionsFromTheFirstSpaceOnly) {
  Command const command{ReadCommand(string_view{"9-A3"}, kLast)};

  EXPECT_EQ(command.number, 9);
  EXPECT_EQ(Text(command.options), "");
}

}  // namespace
}  // namespace utl_test
