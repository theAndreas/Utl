// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// CommandAnswer: the answer line of a command, its fields apart by a space.

#include <gtest/gtest.h>
#include <utl/command/command_answer.h>
#include <utl/command/command_error.h>
#include <utl/string_view.h>

#include <cstdint>

#include "test/support/string_print.h"

namespace utl_test {
namespace {

using utl::CommandAnswer;
using utl::CommandError;

TEST(CommandAnswerTest, PrintsTheCommandFirst) {
  StringPrint out;
  CommandAnswer answer{out};

  answer.PrintCommand(9);

  EXPECT_EQ(out.text, "9");
}

TEST(CommandAnswerTest, PrintsANumberAsAField) {
  StringPrint out;
  CommandAnswer answer{out};

  answer.PrintField('B', uint16_t{65535});

  EXPECT_EQ(out.text, "B=65535");
}

TEST(CommandAnswerTest, PrintsAByteAsAField) {
  StringPrint out;
  CommandAnswer answer{out};

  answer.PrintField('B', uint8_t{255});

  EXPECT_EQ(out.text, "B=255");
}

TEST(CommandAnswerTest, PrintsATextAsAField) {
  StringPrint out;
  CommandAnswer answer{out};

  answer.PrintField('T', utl::string_view{"Hello, cube"});

  EXPECT_EQ(out.text, "T=Hello, cube");
}

TEST(CommandAnswerTest, PrintsAnEmptyTextAsAFieldWithoutValue) {
  StringPrint out;
  CommandAnswer answer{out};

  answer.PrintField('T', utl::string_view{});

  EXPECT_EQ(out.text, "T=");
}

TEST(CommandAnswerTest, PrintsAnErrorOfTheProtocolByItsCode) {
  StringPrint out;
  CommandAnswer answer{out};

  answer.PrintError(CommandError::kUnknownCommand);

  EXPECT_EQ(out.text, "Error=2");
}

TEST(CommandAnswerTest, PrintsAnErrorOfTheProtocolWithItsOption) {
  StringPrint out;
  CommandAnswer answer{out};

  answer.PrintError(CommandError::kOutOfRange, 'A');

  EXPECT_EQ(out.text, "Error=4:A");
}

TEST(CommandAnswerTest, PrintsAnErrorOfItsOwnByItsCode) {
  StringPrint out;
  CommandAnswer answer{out};

  answer.PrintError(utl::kFirstOwnCommandError);

  EXPECT_EQ(out.text, "Error=6");
}

TEST(CommandAnswerTest, PrintsAnErrorOfItsOwnWithItsOption) {
  StringPrint out;
  CommandAnswer answer{out};

  answer.PrintError(uint8_t{255}, 'X');

  EXPECT_EQ(out.text, "Error=255:X");
}

TEST(CommandAnswerTest, SeparatesEachPartByASpace) {
  StringPrint out;
  CommandAnswer answer{out};

  answer.PrintCommand(9);
  answer.PrintError(CommandError::kOutOfRange, 'A');
  answer.PrintField('A', uint16_t{3});
  answer.PrintField('M', uint16_t{1});

  EXPECT_EQ(out.text, "9 Error=4:A A=3 M=1");
}

TEST(CommandAnswerTest, EndsTheLine) {
  StringPrint out;
  CommandAnswer answer{out};

  answer.PrintCommand(8);
  answer.PrintField('V', utl::string_view{"0.2.0"});
  answer.End();

  EXPECT_EQ(out.text, "8 V=0.2.0\r\n");
}

TEST(CommandAnswerTest, EndsALineWithNothingOnIt) {
  StringPrint out;
  CommandAnswer answer{out};

  answer.End();

  EXPECT_EQ(out.text, "\r\n");
}

TEST(CommandAnswerTest, StartsTheNextLineWithoutASpace) {
  StringPrint out;
  CommandAnswer answer{out};
  answer.PrintCommand(1);
  answer.End();

  answer.PrintCommand(2);

  EXPECT_EQ(out.text, "1\r\n2");
}

}  // namespace
}  // namespace utl_test
