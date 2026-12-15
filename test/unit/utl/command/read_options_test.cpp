// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// ReadOptions(): the options of a command, read by its table of options.

#include <avr/pgmspace.h>
#include <gtest/gtest.h>
#include <utl/array.h>
#include <utl/command/command_answer.h>
#include <utl/command/option.h>
#include <utl/command/read_options.h>
#include <utl/flash_span.h>
#include <utl/string_view.h>

#include <string>
#include <vector>

#include "test/support/fixtures/unit/utl/command/read_options_fixture.h"
#include "test/support/string_print.h"

namespace utl_test {
namespace {

using utl::Option;
using utl::OptionArgument;
using utl::OptionType;

using Handed = std::vector<std::string>;

// Tests a kUint8 option, handed on as a uint8_t, with nothing to answer.
TEST(ReadOptionsTest, HandsOnAnOptionOfAByte) {
  OptionsRead const read{ReadFrom(" -A3")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:3"}));
  EXPECT_EQ(read.answer, "");
}

// Tests 0, the least value, which is a value and not the lack of one.
TEST(ReadOptionsTest, HandsOnZero) {
  OptionsRead const read{ReadFrom(" -A0")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:0"}));
  EXPECT_EQ(read.answer, "");
}

// Tests a kUint16 option of a value beyond a byte, handed on as a uint16_t.
TEST(ReadOptionsTest, HandsOnAnOptionOfAWord) {
  OptionsRead const read{ReadFrom(" -S1000")};

  EXPECT_EQ(read.handed, (Handed{"S=u16:1000"}));
}

// Tests a kText option with a space and a comma, handed on as it stands.
TEST(ReadOptionsTest, HandsOnAnOptionOfAText) {
  OptionsRead const read{ReadFrom(" -THello, cube")};

  EXPECT_EQ(read.handed, (Handed{"T=text:Hello, cube"}));
}

// Tests three options in another order than the table's, handed on in the
// line's.
TEST(ReadOptionsTest, HandsOnTheOptionsInTheirOrder) {
  OptionsRead const read{ReadFrom(" -M1 -A3 -S7")};

  EXPECT_EQ(read.handed, (Handed{"M=u8:1", "A=u8:3", "S=u16:7"}));
}

// Tests two options with no space in front of or between them, which the
// next '-' still parts.
TEST(ReadOptionsTest, ReadsOptionsWithoutASpaceBetween) {
  OptionsRead const read{ReadFrom("-A3-M1")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:3", "M=u8:1"}));
}

// Tests a command without options, for which nothing is handed on or
// answered.
TEST(ReadOptionsTest, ReadsNoOptionFromNothing) {
  OptionsRead const read{ReadFrom("")};

  EXPECT_EQ(read.handed, Handed{});
  EXPECT_EQ(read.answer, "");
}

// Tests words in front of the first '-', which are no option and no error.
TEST(ReadOptionsTest, SkipsWhatStandsOutsideAnOption) {
  OptionsRead const read{ReadFrom("all of it -A3")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:3"}));
  EXPECT_EQ(read.answer, "");
}

// Tests a char right behind the digits, skipped up to the next '-' without
// an error.
TEST(ReadOptionsTest, SkipsWhatFollowsANumber) {
  OptionsRead const read{ReadFrom(" -A3x -M1")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:3", "M=u8:1"}));
  EXPECT_EQ(read.answer, "");
}

// Tests a '-' that ends the line, with no name behind it.
TEST(ReadOptionsTest, SkipsAMinusAtTheEnd) {
  OptionsRead const read{ReadFrom(" -A3 -")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:3"}));
  EXPECT_EQ(read.answer, "");
}

// Tests a '-' with a space behind it, as a space is no name.
TEST(ReadOptionsTest, SkipsAMinusBeforeASpace) {
  OptionsRead const read{ReadFrom(" -A3 - ")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:3"}));
  EXPECT_EQ(read.answer, "");
}

// Tests a '-' with a CR behind it, as a control char is no name.
TEST(ReadOptionsTest, SkipsAMinusBeforeAControlChar) {
  OptionsRead const read{ReadFrom(" -\r-A3")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:3"}));
  EXPECT_EQ(read.answer, "");
}

// Tests a '-' with a byte above 127 behind it, which is no ASCII, and a
// negative char where char is signed.
TEST(ReadOptionsTest, SkipsAMinusBeforeAByteAbove127) {
  OptionsRead const read{ReadFrom(" -\xB0 -A3")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:3"}));
  EXPECT_EQ(read.answer, "");
}

// Tests '--', as the user of a shell may type, whose first '-' is skipped.
TEST(ReadOptionsTest, ReadsTheOptionBehindADoubledMinus) {
  OptionsRead const read{ReadFrom(" --A3")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:3"}));
  EXPECT_EQ(read.answer, "");
}

// Tests a '-' with DEL behind it, 127, one beyond '~', the last char that is
// printed.
TEST(ReadOptionsTest, SkipsAMinusBeforeTheCharAfterTheLastPrinted) {
  OptionsRead const read{ReadFrom(" -\x7F -A3")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:3"}));
  EXPECT_EQ(read.answer, "");
}

// Tests '!', the first char printed after the space, which is a name, and
// unknown, not skipped.
TEST(ReadOptionsTest, AnswersAnUnknownNameOfTheFirstPrintedChar) {
  OptionsRead const read{ReadFrom(" -! -A3")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:3"}));
  EXPECT_EQ(read.answer, "Error=3:!");
}

// Tests '~', the last char that is printed, which is a name, and unknown, not
// skipped.
TEST(ReadOptionsTest, AnswersAnUnknownNameOfAnyPrintableChar) {
  OptionsRead const read{ReadFrom(" -~ -A3")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:3"}));
  EXPECT_EQ(read.answer, "Error=3:~");
}

// Tests zeros in front of a number, which do not make it another.
TEST(ReadOptionsTest, ReadsLeadingZeros) {
  OptionsRead const read{ReadFrom(" -A007")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:7"}));
}

// Tests 255, the greatest value of a kUint8 option.
TEST(ReadOptionsTest, ReadsTheGreatestByte) {
  OptionsRead const read{ReadFrom(" -A255")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:255"}));
}

// Tests 65535, the greatest value of a kUint16 option.
TEST(ReadOptionsTest, ReadsTheGreatestWord) {
  OptionsRead const read{ReadFrom(" -S65535")};

  EXPECT_EQ(read.handed, (Handed{"S=u16:65535"}));
}

// Tests 256 for a kUint8 option: answered and not handed on, while the
// option behind it still is.
TEST(ReadOptionsTest, AnswersAByteBeyondItsRange) {
  OptionsRead const read{ReadFrom(" -A256 -M1")};

  EXPECT_EQ(read.handed, (Handed{"M=u8:1"}));
  EXPECT_EQ(read.answer, "Error=4:A");
}

// Tests 65536 for a kUint16 option, one beyond its greatest.
TEST(ReadOptionsTest, AnswersAWordBeyondItsRange) {
  OptionsRead const read{ReadFrom(" -S65536")};

  EXPECT_EQ(read.handed, Handed{});
  EXPECT_EQ(read.answer, "Error=4:S");
}

// Tests -1, which must not wrap around to 255; the option behind it is still
// read.
TEST(ReadOptionsTest, AnswersANegativeNumberAsBeyondItsRange) {
  OptionsRead const read{ReadFrom(" -A-1 -M1")};

  EXPECT_EQ(read.handed, (Handed{"M=u8:1"}));
  EXPECT_EQ(read.answer, "Error=4:A");
}

// Tests -0, answered as any number with a minus, though its value would fit.
TEST(ReadOptionsTest, AnswersMinusZeroAsBeyondItsRange) {
  OptionsRead const read{ReadFrom(" -A-0")};

  EXPECT_EQ(read.handed, Handed{});
  EXPECT_EQ(read.answer, "Error=4:A");
}

// Tests a name with a space behind it, whose number has no digit; the option
// behind it is still read.
TEST(ReadOptionsTest, AnswersANumberWithoutDigits) {
  OptionsRead const read{ReadFrom(" -A -M1")};

  EXPECT_EQ(read.handed, (Handed{"M=u8:1"}));
  EXPECT_EQ(read.answer, "Error=5:A");
}

// Tests a '+' in front of the digits, which a number does not take, as in
// from_chars().
TEST(ReadOptionsTest, AnswersANumberWithAPlus) {
  OptionsRead const read{ReadFrom(" -A+3")};

  EXPECT_EQ(read.handed, Handed{});
  EXPECT_EQ(read.answer, "Error=5:A");
}

// Tests an option right behind a name without digits, whose '-' starts the
// next option, not a negative number.
TEST(ReadOptionsTest, ReadsTheOptionBehindANumberWithoutDigits) {
  OptionsRead const read{ReadFrom("-A-M1")};

  EXPECT_EQ(read.handed, (Handed{"M=u8:1"}));
  EXPECT_EQ(read.answer, "Error=5:A");
}

// Tests a name of a number that ends the line, whose value is missing.
TEST(ReadOptionsTest, AnswersANumberAtTheEnd) {
  OptionsRead const read{ReadFrom(" -A")};

  EXPECT_EQ(read.handed, Handed{});
  EXPECT_EQ(read.answer, "Error=5:A");
}

// Tests a name the table does not hold, answered with that name.
TEST(ReadOptionsTest, AnswersAnUnknownOption) {
  OptionsRead const read{ReadFrom(" -X3")};

  EXPECT_EQ(read.handed, Handed{});
  EXPECT_EQ(read.answer, "Error=3:X");
}

// Tests an option right behind an unknown one, as the reading goes on right
// behind the unknown name.
TEST(ReadOptionsTest, ReadsTheOptionRightBehindAnUnknownOne) {
  OptionsRead const read{ReadFrom(" -X-A3")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:3"}));
  EXPECT_EQ(read.answer, "Error=3:X");
}

// Tests one error of each kind in one line, answered in the order they stand
// in.
TEST(ReadOptionsTest, AnswersEachErrorInItsOrder) {
  OptionsRead const read{ReadFrom(" -X -A -S70000")};

  EXPECT_EQ(read.answer, "Error=3:X Error=5:A Error=4:S");
}

// Tests a text right in front of the next '-', which ends it.
TEST(ReadOptionsTest, EndsATextBeforeTheNextOption) {
  OptionsRead const read{ReadFrom(" -THello-A3")};

  EXPECT_EQ(read.handed, (Handed{"T=text:Hello", "A=u8:3"}));
}

// Tests two spaces between a text and the next option, which the text does
// not keep.
TEST(ReadOptionsTest, EndsATextBeforeTheSpacesInFrontOfTheNextOption) {
  OptionsRead const read{ReadFrom(" -THello  -A3")};

  EXPECT_EQ(read.handed, (Handed{"T=text:Hello", "A=u8:3"}));
}

// Tests a space at the end of the line, as a terminal may send, which the
// text does not keep.
TEST(ReadOptionsTest, EndsATextBeforeTheSpacesAtTheEnd) {
  OptionsRead const read{ReadFrom(" -THello ")};

  EXPECT_EQ(read.handed, (Handed{"T=text:Hello"}));
}

// Tests a space at the start of a text, which is part of it.
TEST(ReadOptionsTest, KeepsTheSpacesInFrontOfAText) {
  OptionsRead const read{ReadFrom(" -T Hello")};

  EXPECT_EQ(read.handed, (Handed{"T=text: Hello"}));
}

// Tests the name of a text right in front of the next '-', handed on as an
// empty text, not answered.
TEST(ReadOptionsTest, HandsOnAnEmptyTextBeforeTheNextOption) {
  OptionsRead const read{ReadFrom(" -T-A3")};

  EXPECT_EQ(read.handed, (Handed{"T=text:", "A=u8:3"}));
}

// Tests the name of a text that ends the line, handed on empty, where a
// number would be answered.
TEST(ReadOptionsTest, HandsOnAnEmptyTextAtTheEnd) {
  OptionsRead const read{ReadFrom(" -T")};

  EXPECT_EQ(read.handed, (Handed{"T=text:"}));
  EXPECT_EQ(read.answer, "");
}

// Tests a text of spaces alone, which are all dropped as the spaces at its
// end.
TEST(ReadOptionsTest, HandsOnATextOfSpacesAsEmpty) {
  OptionsRead const read{ReadFrom(" -T   ")};

  EXPECT_EQ(read.handed, (Handed{"T=text:"}));
}

// A table with a type OptionType does not name, as a table in flash may
// hold one.
constexpr utl::array<Option, 2> kUnnamedType PROGMEM{
    {{'U', static_cast<OptionType>(7)}, {'A', OptionType::kUint8}}};

// Tests an option whose type in the table is 7, answered as unknown, while
// the option behind it is still read.
TEST(ReadOptionsTest, AnswersAnOptionOfATypeNotNamedAsUnknown) {
  StringPrint out;
  utl::CommandAnswer answer{out};
  std::vector<std::string> handed;
  auto record{[&handed](OptionArgument const& argument) {
    handed.push_back(Describe(argument));
  }};

  utl::ReadOptions(" -U3 -A1", utl::flash_span<Option>{kUnnamedType}, record,
                   answer);

  EXPECT_EQ(handed, (Handed{"A=u8:1"}));
  EXPECT_EQ(out.text, "Error=3:U");
}

}  // namespace
}  // namespace utl_test
