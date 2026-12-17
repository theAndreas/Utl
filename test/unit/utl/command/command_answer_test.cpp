// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// CommandAnswer: the answer line of a command, its fields apart by a space.

#include <Arduino.h>
#include <gtest/gtest.h>
#include <utl/command/command_error.h>
#include <utl/string_view.h>

#include <cstdint>
#include <string>

#include "test/support/case_name.h"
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
 * Test that a field may be named by a word kept in flash rather than by the
 * char of an option, as a value that answers no option of its own is.
 */
TEST(CommandAnswerTest, PrintsAFieldWithALongName) {
  StringPrint out;
  CommandAnswer answer{out};

  answer.PrintField(F("RpcId"), uint16_t{22});

  EXPECT_EQ(out.text, "RpcId=22");
}

/*!
 * Test that no error is printed as code 0, which a command that carries
 * something out answers so that the other end knows it was.
 */
TEST(CommandAnswerTest, PrintsNoErrorAsCodeZero) {
  StringPrint out;
  CommandAnswer answer{out};

  answer.PrintError(CommandError::kNone);

  EXPECT_EQ(out.text, "Error=0");
}

/*!
 * Test that an error of what the command called is printed with that part
 * in front of it, its name, its number and a colon, as one part of the line
 * between the others.
 */
TEST(CommandAnswerTest, PrintsAnErrorWithItsSource) {
  StringPrint out;
  CommandAnswer answer{out};

  answer.PrintCommand(2);
  answer.PrintError(ErrorSource{F("Api"), 3}, utl::kFirstOwnCommandError);
  answer.PrintField('R', uint16_t{10});

  EXPECT_EQ(out.text, "2 Api=3:Error=6 R=10");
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

/*!
 * Test that a field of a number of each width shows the least and the
 * greatest it holds, its minus with it, as each width is written by its own
 * overload.
 */
TEST_P(CommandAnswerNumberTest, PrintsTheNumber) {
  EXPECT_EQ(LineOf(GetParam().print), GetParam().expected);
}

INSTANTIATE_TEST_SUITE_P(
    EachWidth, CommandAnswerNumberTest,
    ::testing::Values(
        NumberFieldCase{
            "Int8Least",
            [](CommandAnswer& answer) { answer.PrintField('N', int8_t{-128}); },
            "N=-128"},
        NumberFieldCase{
            "Int8Greatest",
            [](CommandAnswer& answer) { answer.PrintField('N', int8_t{127}); },
            "N=127"},
        NumberFieldCase{"Int16Least",
                        [](CommandAnswer& answer) {
                          answer.PrintField('N', int16_t{-32768});
                        },
                        "N=-32768"},
        NumberFieldCase{"Int32Least",
                        [](CommandAnswer& answer) {
                          answer.PrintField('N', int32_t{-2147483647 - 1});
                        },
                        "N=-2147483648"},
        NumberFieldCase{"Int64Least",
                        [](CommandAnswer& answer) {
                          answer.PrintField(
                              'N', int64_t{-9223372036854775807LL - 1});
                        },
                        "N=-9223372036854775808"},
        NumberFieldCase{"Int64Greatest",
                        [](CommandAnswer& answer) {
                          answer.PrintField('N',
                                            int64_t{9223372036854775807LL});
                        },
                        "N=9223372036854775807"},
        NumberFieldCase{
            "Uint8Greatest",
            [](CommandAnswer& answer) { answer.PrintField('N', uint8_t{255}); },
            "N=255"},
        NumberFieldCase{"Uint32Greatest",
                        [](CommandAnswer& answer) {
                          answer.PrintField('N', uint32_t{4294967295u});
                        },
                        "N=4294967295"},
        NumberFieldCase{"Uint64Greatest",
                        [](CommandAnswer& answer) {
                          answer.PrintField('N',
                                            uint64_t{18446744073709551615uLL});
                        },
                        "N=18446744073709551615"}),
    CaseName{});

}  // namespace
}  // namespace utl_test
