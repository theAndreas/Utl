// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// CommandAnswer: the answer line of a command, its fields apart by a space.

#include <gtest/gtest.h>
#include <utl/command/command_error.h>
#include <utl/string_view.h>

#include <cstdint>
#include <string>

#include "test/support/fixtures/unit/utl/command/command_answer_fixture.h"
#include "test/support/string_print.h"

namespace utl_test {
namespace {

/*!
 * Test that the first part of a line takes no space in front of it.
 */
TEST(CommandAnswerTest, PrintsTheCommandFirst) {
  StringPrint out;
  CommandAnswer answer{out};

  answer.PrintCommand(9);

  EXPECT_EQ(out.text, "9");
}

/*!
 * Test that a field of the greatest uint16_t shows all five of its digits.
 */
TEST(CommandAnswerTest, PrintsANumberAsAField) {
  StringPrint out;
  CommandAnswer answer{out};

  answer.PrintField('B', uint16_t{65535});

  EXPECT_EQ(out.text, "B=65535");
}

/*!
 * Test that a field of the greatest uint8_t is printed as a number, not as
 * the char it would be.
 */
TEST(CommandAnswerTest, PrintsAByteAsAField) {
  StringPrint out;
  CommandAnswer answer{out};

  answer.PrintField('B', uint8_t{255});

  EXPECT_EQ(out.text, "B=255");
}

/*!
 * Test that a text with a space and a comma in it is printed as it is.
 */
TEST(CommandAnswerTest, PrintsATextAsAField) {
  StringPrint out;
  CommandAnswer answer{out};

  answer.PrintField('T', utl::string_view{"Hello, cube"});

  EXPECT_EQ(out.text, "T=Hello, cube");
}

/*!
 * Test that the field of an empty text keeps its name and its '='.
 */
TEST(CommandAnswerTest, PrintsAnEmptyTextAsAFieldWithoutValue) {
  StringPrint out;
  CommandAnswer answer{out};

  answer.PrintField('T', utl::string_view{});

  EXPECT_EQ(out.text, "T=");
}

/*!
 * Test that an error of the line as a whole, which names no option, is
 * printed by its code alone.
 */
TEST(CommandAnswerTest, PrintsAnErrorOfTheProtocolByItsCode) {
  StringPrint out;
  CommandAnswer answer{out};

  answer.PrintError(CommandError::kUnknownCommand);

  EXPECT_EQ(out.text, "Error=2");
}

/*!
 * Test that an error of one option is printed with the name of the option
 * behind its code and a colon.
 */
TEST(CommandAnswerTest, PrintsAnErrorOfTheProtocolWithItsOption) {
  StringPrint out;
  CommandAnswer answer{out};

  answer.PrintError(CommandError::kOutOfRange, 'A');

  EXPECT_EQ(out.text, "Error=4:A");
}

/*!
 * Test that the first code an application may take for an error of its own
 * is printed as it is.
 */
TEST(CommandAnswerTest, PrintsAnErrorOfItsOwnByItsCode) {
  StringPrint out;
  CommandAnswer answer{out};

  answer.PrintError(utl::kFirstOwnCommandError);

  EXPECT_EQ(out.text, "Error=6");
}

/*!
 * Test that the greatest code of a byte is printed with the option it is
 * of.
 */
TEST(CommandAnswerTest, PrintsAnErrorOfItsOwnWithItsOption) {
  StringPrint out;
  CommandAnswer answer{out};

  answer.PrintError(uint8_t{255}, 'X');

  EXPECT_EQ(out.text, "Error=255:X");
}

/*!
 * Test that the parts of a line of each kind of part, as a command with an
 * error answers, are apart by a space.
 *
 * - the command, an error and two fields printed in turn
 * - one space between each two, none in front of the first
 */
TEST(CommandAnswerTest, SeparatesEachPartByASpace) {
  StringPrint out;
  CommandAnswer answer{out};

  answer.PrintCommand(9);
  answer.PrintError(CommandError::kOutOfRange, 'A');
  answer.PrintField('A', uint16_t{3});
  answer.PrintField('M', uint16_t{1});

  EXPECT_EQ(out.text, "9 Error=4:A A=3 M=1");
}

/*!
 * Test that a line ends as a terminal shows it, by CR LF, right behind its
 * last field.
 */
TEST(CommandAnswerTest, EndsTheLine) {
  StringPrint out;
  CommandAnswer answer{out};

  answer.PrintCommand(8);
  answer.PrintField('V', utl::string_view{"0.2.0"});
  answer.End();

  EXPECT_EQ(out.text, "8 V=0.2.0\r\n");
}

/*!
 * Test that an end before any part still ends a line.
 */
TEST(CommandAnswerTest, EndsALineWithNothingOnIt) {
  StringPrint out;
  CommandAnswer answer{out};

  answer.End();

  EXPECT_EQ(out.text, "\r\n");
}

/*!
 * Test that the part after an end starts a line of its own.
 *
 * - a line of command 1, ended
 * - command 2 then printed with no space in front of it
 */
TEST(CommandAnswerTest, StartsTheNextLineWithoutASpace) {
  StringPrint out;
  CommandAnswer answer{out};
  answer.PrintCommand(1);
  answer.End();

  answer.PrintCommand(2);

  EXPECT_EQ(out.text, "1\r\n2");
}

/*!
 * Test that an answer made of a function writes the whole line through it,
 * char by char, its end among them, with no Print behind it.
 */
TEST(CommandAnswerTest, WritesTheLineThroughAFunction) {
  std::string line;
  auto const put{[&line](char character) { line.push_back(character); }};
  CommandAnswer answer{put};

  answer.PrintCommand(9);
  answer.PrintError(CommandError::kOutOfRange, 'A');
  answer.PrintField('A', uint16_t{65535});
  answer.PrintField('T', utl::string_view{"Hi"});
  answer.End();

  EXPECT_EQ(line, "9 Error=4:A A=65535 T=Hi\r\n");
}

}  // namespace
}  // namespace utl_test
