// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// ReadCommand(): the number of a command and its options, from a line.

#include <gtest/gtest.h>
#include <stdint.h>
#include <utl/command/read_command.h>
#include <utl/string_view.h>

#include <string>

namespace utl_test {
namespace {

using utl::Command;
using utl::kNoCommand;
using utl::ReadCommand;
using utl::string_view;

constexpr uint8_t kLast{12};

std::string Text(string_view view) {
  return std::string(view.data(), view.size());
}

TEST(ReadCommandTest, ReadsTheNumberAndTheOptions) {
  Command const command{ReadCommand(string_view{"9 -A3 -M1"}, kLast)};

  EXPECT_EQ(command.number, 9);
  EXPECT_EQ(Text(command.options), " -A3 -M1");
}

TEST(ReadCommandTest, ReadsACommandWithoutOptions) {
  Command const command{ReadCommand(string_view{"12"}, kLast)};

  EXPECT_EQ(command.number, 12);
  EXPECT_EQ(Text(command.options), "");
}

TEST(ReadCommandTest, ReadsTheLastCommand) {
  Command const command{ReadCommand(string_view{"12 -A"}, kLast)};

  EXPECT_EQ(command.number, 12);
}

TEST(ReadCommandTest, ReadsNoCommandBeyondTheLast) {
  Command const command{ReadCommand(string_view{"13 -A"}, kLast)};

  EXPECT_EQ(command.number, kNoCommand);
}

TEST(ReadCommandTest, ReadsNoCommandOfManyDigits) {
  Command const command{ReadCommand(string_view{"65537"}, 255)};

  EXPECT_EQ(command.number, kNoCommand);
}

TEST(ReadCommandTest, ReadsNoCommandOneBeyondAByte) {
  Command const command{ReadCommand(string_view{"256"}, 255)};

  EXPECT_EQ(command.number, kNoCommand);
}

TEST(ReadCommandTest, ReadsNoCommandWhereThereIsNone) {
  Command const command{ReadCommand(string_view{"1 -A3"}, 0)};

  EXPECT_EQ(command.number, kNoCommand);
}

TEST(ReadCommandTest, ReadsTheGreatestCommand) {
  Command const command{ReadCommand(string_view{"255"}, 255)};

  EXPECT_EQ(command.number, 255);
}

TEST(ReadCommandTest, ReadsZeroAsNoCommand) {
  Command const command{ReadCommand(string_view{"0"}, kLast)};

  EXPECT_EQ(command.number, kNoCommand);
}

TEST(ReadCommandTest, ReadsLeadingZeros) {
  Command const command{ReadCommand(string_view{"0009"}, kLast)};

  EXPECT_EQ(command.number, 9);
}

TEST(ReadCommandTest, ReadsNoCommandFromALineWithoutDigits) {
  Command const command{ReadCommand(string_view{"x 9"}, kLast)};

  EXPECT_EQ(command.number, kNoCommand);
}

TEST(ReadCommandTest, ReadsNoCommandFromAnEmptyLine) {
  Command const command{ReadCommand(string_view{}, kLast)};

  EXPECT_EQ(command.number, kNoCommand);
  EXPECT_EQ(Text(command.options), "");
}

TEST(ReadCommandTest, StopsTheNumberAtTheFirstCharNoDigit) {
  Command const command{ReadCommand(string_view{"9x -A3"}, kLast)};

  EXPECT_EQ(command.number, 9);
  EXPECT_EQ(Text(command.options), " -A3");
}

TEST(ReadCommandTest, TakesTheOptionsFromTheFirstSpaceOnly) {
  Command const command{ReadCommand(string_view{"9-A3"}, kLast)};

  EXPECT_EQ(command.number, 9);
  EXPECT_EQ(Text(command.options), "");
}

}  // namespace
}  // namespace utl_test
