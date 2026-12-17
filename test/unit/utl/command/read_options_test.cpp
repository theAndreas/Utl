// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// ReadOptions(): the options of a command, read by its table of options.

#include <avr/pgmspace.h>
#include <gtest/gtest.h>
#include <utl/array.h>
#include <utl/command/command_answer.h>
#include <utl/command/read_options.h>
#include <utl/config.h>  // IWYU pragma: keep
#include <utl/flash_span.h>
#include <utl/string_view.h>

#include <string>
#include <vector>

#include "test/support/case_name.h"
#include "test/support/fixtures/unit/utl/command/read_options_fixture.h"
#include "test/support/string_print.h"

namespace utl_test {
namespace {

/*!
 * Test that a kUint8 option is handed on as a uint8_t, with nothing to answer.
 */
TEST(ReadOptionsTest, HandsOnAnOptionOfAByte) {
  OptionsRead const read{ReadFrom(" -A3")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:3"}));
  EXPECT_EQ(read.answer, "");
}

/*!
 * Test that 0, the least value, is handed on as a value and not taken for the
 * lack of one.
 */
TEST(ReadOptionsTest, HandsOnZero) {
  OptionsRead const read{ReadFrom(" -A0")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:0"}));
  EXPECT_EQ(read.answer, "");
}

/*!
 * Test that a kUint16 option of a value beyond a byte is handed on as a
 * uint16_t.
 */
TEST(ReadOptionsTest, HandsOnAnOptionOfAWord) {
  OptionsRead const read{ReadFrom(" -S1000")};

  EXPECT_EQ(read.handed, (Handed{"S=u16:1000"}));
}

/*!
 * Test that a kText option with a space and a comma is handed on as it stands.
 */
TEST(ReadOptionsTest, HandsOnAnOptionOfAText) {
  OptionsRead const read{ReadFrom(" -THello, cube")};

  EXPECT_EQ(read.handed, (Handed{"T=text:Hello, cube"}));
}

/*!
 * Test that three options in another order than the table's are handed on in
 * the line's.
 */
TEST(ReadOptionsTest, HandsOnTheOptionsInTheirOrder) {
  OptionsRead const read{ReadFrom(" -M1 -A3 -S7")};

  EXPECT_EQ(read.handed, (Handed{"M=u8:1", "A=u8:3", "S=u16:7"}));
}

/*!
 * Test that two options with no space in front of or between them are read, as
 * the next '-' still parts them.
 */
TEST(ReadOptionsTest, ReadsOptionsWithoutASpaceBetween) {
  OptionsRead const read{ReadFrom("-A3-M1")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:3", "M=u8:1"}));
}

/*!
 * Test that for a command without options nothing is handed on or answered.
 */
TEST(ReadOptionsTest, ReadsNoOptionFromNothing) {
  OptionsRead const read{ReadFrom("")};

  EXPECT_EQ(read.handed, Handed{});
  EXPECT_EQ(read.answer, "");
}

/*!
 * Test that words in front of the first '-' are skipped, as they are no option
 * and no error.
 */
TEST(ReadOptionsTest, SkipsWhatStandsOutsideAnOption) {
  OptionsRead const read{ReadFrom("all of it -A3")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:3"}));
  EXPECT_EQ(read.answer, "");
}

/*!
 * Test that a char right behind the digits is skipped up to the next '-'
 * without an error.
 */
TEST(ReadOptionsTest, SkipsWhatFollowsANumber) {
  OptionsRead const read{ReadFrom(" -A3x -M1")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:3", "M=u8:1"}));
  EXPECT_EQ(read.answer, "");
}

/*!
 * Test that a '-' that ends the line, with no name behind it, is skipped.
 */
TEST(ReadOptionsTest, SkipsAMinusAtTheEnd) {
  OptionsRead const read{ReadFrom(" -A3 -")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:3"}));
  EXPECT_EQ(read.answer, "");
}

/*!
 * Test that a '-' with a space behind it is skipped, as a space is no name.
 */
TEST(ReadOptionsTest, SkipsAMinusBeforeASpace) {
  OptionsRead const read{ReadFrom(" -A3 - ")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:3"}));
  EXPECT_EQ(read.answer, "");
}

/*!
 * Test that a '-' with a CR behind it is skipped, as a control char is no
 * name.
 */
TEST(ReadOptionsTest, SkipsAMinusBeforeAControlChar) {
  OptionsRead const read{ReadFrom(" -\r-A3")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:3"}));
  EXPECT_EQ(read.answer, "");
}

/*!
 * Test that a '-' with a byte above 127 behind it is skipped, a byte that is no
 * ASCII, and a negative char where char is signed.
 */
TEST(ReadOptionsTest, SkipsAMinusBeforeAByteAbove127) {
  OptionsRead const read{ReadFrom(" -\xB0 -A3")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:3"}));
  EXPECT_EQ(read.answer, "");
}

/*!
 * Test that of '--', as the user of a shell may type, the first '-' is skipped
 * and the option behind it is read.
 */
TEST(ReadOptionsTest, ReadsTheOptionBehindADoubledMinus) {
  OptionsRead const read{ReadFrom(" --A3")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:3"}));
  EXPECT_EQ(read.answer, "");
}

/*!
 * Test that a '-' with DEL behind it, 127, one beyond '~', the last char that
 * is printed, is skipped.
 */
TEST(ReadOptionsTest, SkipsAMinusBeforeTheCharAfterTheLastPrinted) {
  OptionsRead const read{ReadFrom(" -\x7F -A3")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:3"}));
  EXPECT_EQ(read.answer, "");
}

/*!
 * Test that '!', the first char printed after the space, is a name, and is
 * answered as unknown, not skipped.
 */
TEST(ReadOptionsTest, AnswersAnUnknownNameOfTheFirstPrintedChar) {
  OptionsRead const read{ReadFrom(" -! -A3")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:3"}));
  EXPECT_EQ(read.answer, "Error=3:!");
}

/*!
 * Test that '~', the last char that is printed, is a name, and is answered as
 * unknown, not skipped.
 */
TEST(ReadOptionsTest, AnswersAnUnknownNameOfAnyPrintableChar) {
  OptionsRead const read{ReadFrom(" -~ -A3")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:3"}));
  EXPECT_EQ(read.answer, "Error=3:~");
}

/*!
 * Test that zeros in front of a number do not make it another.
 */
TEST(ReadOptionsTest, ReadsLeadingZeros) {
  OptionsRead const read{ReadFrom(" -A007")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:7"}));
}

/*!
 * Test that 255, the greatest value of a kUint8 option, is read.
 */
TEST(ReadOptionsTest, ReadsTheGreatestByte) {
  OptionsRead const read{ReadFrom(" -A255")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:255"}));
}

/*!
 * Test that 65535, the greatest value of a kUint16 option, is read.
 */
TEST(ReadOptionsTest, ReadsTheGreatestWord) {
  OptionsRead const read{ReadFrom(" -S65535")};

  EXPECT_EQ(read.handed, (Handed{"S=u16:65535"}));
}

/*!
 * Test that 256 for a kUint8 option is answered and not handed on, while the
 * option behind it still is.
 */
TEST(ReadOptionsTest, AnswersAByteBeyondItsRange) {
  OptionsRead const read{ReadFrom(" -A256 -M1")};

  EXPECT_EQ(read.handed, (Handed{"M=u8:1"}));
  EXPECT_EQ(read.answer, "Error=4:A");
}

/*!
 * Test that 65536 for a kUint8 option, beyond a uint16_t as well, is answered,
 * and the option behind it is still read: the reading behind its last digit.
 */
TEST(ReadOptionsTest, AnswersAByteBeyondAWord) {
  OptionsRead const read{ReadFrom(" -A65536 -M1")};

  EXPECT_EQ(read.handed, (Handed{"M=u8:1"}));
  EXPECT_EQ(read.answer, "Error=4:A");
}

/*!
 * Test that -65536, whose digits are beyond a uint16_t, is answered as beyond
 * the range, and the option behind it is still read.
 */
TEST(ReadOptionsTest, AnswersANegativeNumberBeyondAWord) {
  OptionsRead const read{ReadFrom(" -A-65536 -M1")};

  EXPECT_EQ(read.handed, (Handed{"M=u8:1"}));
  EXPECT_EQ(read.answer, "Error=4:A");
}

/*!
 * Test that 65536 for a kUint16 option, one beyond its greatest, is answered.
 */
TEST(ReadOptionsTest, AnswersAWordBeyondItsRange) {
  OptionsRead const read{ReadFrom(" -S65536")};

  EXPECT_EQ(read.handed, Handed{});
  EXPECT_EQ(read.answer, "Error=4:S");
}

/*!
 * Test that -1, which must not wrap around to 255, is answered as beyond the
 * range, and the option behind it is still read.
 */
TEST(ReadOptionsTest, AnswersANegativeNumberAsBeyondItsRange) {
  OptionsRead const read{ReadFrom(" -A-1 -M1")};

  EXPECT_EQ(read.handed, (Handed{"M=u8:1"}));
  EXPECT_EQ(read.answer, "Error=4:A");
}

/*!
 * Test that -0 is answered as any number with a minus, though its value would
 * fit.
 */
TEST(ReadOptionsTest, AnswersMinusZeroAsBeyondItsRange) {
  OptionsRead const read{ReadFrom(" -A-0")};

  EXPECT_EQ(read.handed, Handed{});
  EXPECT_EQ(read.answer, "Error=4:A");
}

/*!
 * Test that a name with a space behind it, whose number has no digit, is
 * answered, and the option behind it is still read.
 */
TEST(ReadOptionsTest, AnswersANumberWithoutDigits) {
  OptionsRead const read{ReadFrom(" -A -M1")};

  EXPECT_EQ(read.handed, (Handed{"M=u8:1"}));
  EXPECT_EQ(read.answer, "Error=5:A");
}

/*!
 * Test that a '+' in front of the digits, which a number does not take, as in
 * from_chars(), is answered.
 */
TEST(ReadOptionsTest, AnswersANumberWithAPlus) {
  OptionsRead const read{ReadFrom(" -A+3")};

  EXPECT_EQ(read.handed, Handed{});
  EXPECT_EQ(read.answer, "Error=5:A");
}

/*!
 * Test that an option right behind a name without digits is read, as its '-'
 * starts the next option, not a negative number.
 */
TEST(ReadOptionsTest, ReadsTheOptionBehindANumberWithoutDigits) {
  OptionsRead const read{ReadFrom("-A-M1")};

  EXPECT_EQ(read.handed, (Handed{"M=u8:1"}));
  EXPECT_EQ(read.answer, "Error=5:A");
}

/*!
 * Test that a name of a number that ends the line, whose value is missing, is
 * answered.
 */
TEST(ReadOptionsTest, AnswersANumberAtTheEnd) {
  OptionsRead const read{ReadFrom(" -A")};

  EXPECT_EQ(read.handed, Handed{});
  EXPECT_EQ(read.answer, "Error=5:A");
}

/*!
 * Test that a name the table does not hold is answered with that name.
 */
TEST(ReadOptionsTest, AnswersAnUnknownOption) {
  OptionsRead const read{ReadFrom(" -X3")};

  EXPECT_EQ(read.handed, Handed{});
  EXPECT_EQ(read.answer, "Error=3:X");
}

/*!
 * Test that an option right behind an unknown one is read, as the reading goes
 * on right behind the unknown name.
 */
TEST(ReadOptionsTest, ReadsTheOptionRightBehindAnUnknownOne) {
  OptionsRead const read{ReadFrom(" -X-A3")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:3"}));
  EXPECT_EQ(read.answer, "Error=3:X");
}

/*!
 * Test that one error of each kind in one line is answered in the order they
 * stand in.
 */
TEST(ReadOptionsTest, AnswersEachErrorInItsOrder) {
  OptionsRead const read{ReadFrom(" -X -A -S70000")};

  EXPECT_EQ(read.answer, "Error=3:X Error=5:A Error=4:S");
}

/*!
 * Test that a text right in front of the next '-' is ended by it.
 */
TEST(ReadOptionsTest, EndsATextBeforeTheNextOption) {
  OptionsRead const read{ReadFrom(" -THello-A3")};

  EXPECT_EQ(read.handed, (Handed{"T=text:Hello", "A=u8:3"}));
}

/*!
 * Test that a text does not keep the two spaces between it and the next option.
 */
TEST(ReadOptionsTest, EndsATextBeforeTheSpacesInFrontOfTheNextOption) {
  OptionsRead const read{ReadFrom(" -THello  -A3")};

  EXPECT_EQ(read.handed, (Handed{"T=text:Hello", "A=u8:3"}));
}

/*!
 * Test that a text does not keep a space at the end of the line, as a terminal
 * may send.
 */
TEST(ReadOptionsTest, EndsATextBeforeTheSpacesAtTheEnd) {
  OptionsRead const read{ReadFrom(" -THello ")};

  EXPECT_EQ(read.handed, (Handed{"T=text:Hello"}));
}

/*!
 * Test that a space at the start of a text is kept as part of it.
 */
TEST(ReadOptionsTest, KeepsTheSpacesInFrontOfAText) {
  OptionsRead const read{ReadFrom(" -T Hello")};

  EXPECT_EQ(read.handed, (Handed{"T=text: Hello"}));
}

/*!
 * Test that the name of a text right in front of the next '-' is handed on as
 * an empty text, not answered.
 */
TEST(ReadOptionsTest, HandsOnAnEmptyTextBeforeTheNextOption) {
  OptionsRead const read{ReadFrom(" -T-A3")};

  EXPECT_EQ(read.handed, (Handed{"T=text:", "A=u8:3"}));
}

/*!
 * Test that the name of a text that ends the line is handed on empty, where a
 * number would be answered.
 */
TEST(ReadOptionsTest, HandsOnAnEmptyTextAtTheEnd) {
  OptionsRead const read{ReadFrom(" -T")};

  EXPECT_EQ(read.handed, (Handed{"T=text:"}));
  EXPECT_EQ(read.answer, "");
}

/*!
 * Test that a text of spaces alone is handed on empty, as all of them are
 * dropped as the spaces at its end.
 */
TEST(ReadOptionsTest, HandsOnATextOfSpacesAsEmpty) {
  OptionsRead const read{ReadFrom(" -T   ")};

  EXPECT_EQ(read.handed, (Handed{"T=text:"}));
}

/*!
 * Test that an option whose type in the table is 255, which OptionType does
 * not name with any switch, is answered as unknown, while the option behind it
 * is still read.
 */
TEST(ReadOptionsTest, AnswersAnOptionOfATypeNotNamedAsUnknown) {
  // A table in flash may hold a type OptionType does not name.
  static constexpr utl::array<Option, 2> kUnnamedType PROGMEM{
      {{'U', static_cast<OptionType>(255)}, {'A', OptionType::kUint8}}};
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

/*!
 * Test that an option of each type of a number that is switched on hands on
 * its least and its greatest value as that type, and answers one beyond, as
 * each type is read by its own width; a uint8_t whatever the switches.
 */
TEST_P(ReadOptionsOfSwitchedTypeTest, ReadsTheValue) {
  SwitchedTypeCase const& test_case{GetParam()};

  OptionsRead const read{test_case.read(test_case.options)};

  Handed const handed{(*test_case.handed == '\0') ? Handed{}
                                                  : Handed{test_case.handed}};
  EXPECT_EQ(read.handed, handed);
  EXPECT_EQ(read.answer, test_case.answer);
}

INSTANTIATE_TEST_SUITE_P(
    EachType, ReadOptionsOfSwitchedTypeTest,
    ::testing::Values(
#if UTL_COMMAND_OPTION_INT8
        SwitchedTypeCase{"Int8Least", ReadOfType<OptionType::kInt8>, " -N-128",
                         "N=i8:-128", ""},
        SwitchedTypeCase{"Int8Greatest", ReadOfType<OptionType::kInt8>,
                         " -N127", "N=i8:127", ""},
        SwitchedTypeCase{"Int8BelowItsRange", ReadOfType<OptionType::kInt8>,
                         " -N-129", "", "Error=4:N"},
        SwitchedTypeCase{"Int8BeyondItsRange", ReadOfType<OptionType::kInt8>,
                         " -N128", "", "Error=4:N"},
#endif
#if UTL_COMMAND_OPTION_INT16
        SwitchedTypeCase{"Int16Least", ReadOfType<OptionType::kInt16>,
                         " -N-32768", "N=i16:-32768", ""},
        SwitchedTypeCase{"Int16Greatest", ReadOfType<OptionType::kInt16>,
                         " -N32767", "N=i16:32767", ""},
        SwitchedTypeCase{"Int16BelowItsRange", ReadOfType<OptionType::kInt16>,
                         " -N-32769", "", "Error=4:N"},
#endif
#if UTL_COMMAND_OPTION_INT32
        SwitchedTypeCase{"Int32Least", ReadOfType<OptionType::kInt32>,
                         " -N-2147483648", "N=i32:-2147483648", ""},
        SwitchedTypeCase{"Int32Greatest", ReadOfType<OptionType::kInt32>,
                         " -N2147483647", "N=i32:2147483647", ""},
        SwitchedTypeCase{"Int32BeyondItsRange", ReadOfType<OptionType::kInt32>,
                         " -N2147483648", "", "Error=4:N"},
#endif
#if UTL_COMMAND_OPTION_INT64
        SwitchedTypeCase{"Int64Least", ReadOfType<OptionType::kInt64>,
                         " -N-9223372036854775808",
                         "N=i64:-9223372036854775808", ""},
        SwitchedTypeCase{"Int64Greatest", ReadOfType<OptionType::kInt64>,
                         " -N9223372036854775807", "N=i64:9223372036854775807",
                         ""},
        SwitchedTypeCase{"Int64BeyondItsRange", ReadOfType<OptionType::kInt64>,
                         " -N9223372036854775808", "", "Error=4:N"},
#endif
#if UTL_COMMAND_OPTION_UINT32
        SwitchedTypeCase{"Uint32Greatest", ReadOfType<OptionType::kUint32>,
                         " -N4294967295", "N=u32:4294967295", ""},
        SwitchedTypeCase{"Uint32BeyondItsRange",
                         ReadOfType<OptionType::kUint32>, " -N4294967296", "",
                         "Error=4:N"},
        SwitchedTypeCase{"Uint32Negative", ReadOfType<OptionType::kUint32>,
                         " -N-1", "", "Error=4:N"},
#endif
#if UTL_COMMAND_OPTION_UINT64
        SwitchedTypeCase{"Uint64Greatest", ReadOfType<OptionType::kUint64>,
                         " -N18446744073709551615",
                         "N=u64:18446744073709551615", ""},
        SwitchedTypeCase{"Uint64BeyondItsRange",
                         ReadOfType<OptionType::kUint64>,
                         " -N18446744073709551616", "", "Error=4:N"},
#endif
#if UTL_COMMAND_OPTION_FLOAT
        SwitchedTypeCase{"FloatFraction", ReadOfType<OptionType::kFloat>,
                         " -N2.5", "N=float:2.5", ""},
        SwitchedTypeCase{"FloatNegativeWithExponent",
                         ReadOfType<OptionType::kFloat>, " -N-2.5e-1",
                         "N=float:-0.25", ""},
        SwitchedTypeCase{"FloatBeyondItsRange", ReadOfType<OptionType::kFloat>,
                         " -N1e39", "", "Error=4:N"},
#endif
        // The last case, whatever the switches, so that each case above can
        // end in a comma: a uint8_t, which needs no switch.
        SwitchedTypeCase{"Uint8", ReadOfType<OptionType::kUint8>, " -N7",
                         "N=u8:7", ""}),
    CaseName{});

#if UTL_COMMAND_OPTION_INT8
/*!
 * Test that a minus right behind the name of a signed option, with no digit
 * behind it, starts the next option rather than a number, as for an unsigned
 * one: the option is answered, and the next is read. An int8_t for every
 * signed type, as each reads its minus through from_chars() alike.
 */
TEST(ReadOptionsTest, ReadsTheOptionBehindASignedNumberWithoutDigits) {
  OptionsRead const read{ReadOfType<OptionType::kInt8>(" -N-A1")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:1"}));
  EXPECT_EQ(read.answer, "Error=5:N");
}
#endif

#if UTL_COMMAND_OPTION_FLOAT
/*!
 * Test that a minus right behind the name of a float option, with no digit
 * behind it, starts the next option rather than a number.
 */
TEST(ReadOptionsTest, ReadsTheOptionBehindAFloatWithoutDigits) {
  OptionsRead const read{ReadOfType<OptionType::kFloat>(" -N-A1")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:1"}));
  EXPECT_EQ(read.answer, "Error=5:N");
}
#endif

#if UTL_COMMAND_OPTION_CHAR
/*!
 * Test that a kChar option hands on the char right behind its name, and that
 * what follows it up to the next option is skipped, as behind a number.
 */
TEST(ReadOptionsTest, HandsOnTheCharBehindTheName) {
  OptionsRead const read{ReadOfType<OptionType::kChar>(" -Nxyz -A1")};

  EXPECT_EQ(read.handed, (Handed{"N=char:x", "A=u8:1"}));
  EXPECT_EQ(read.answer, "");
}

/*!
 * Test that a kChar option with a space behind its name, which names no
 * char, is answered as without a value, and the next option is still read.
 */
TEST(ReadOptionsTest, AnswersACharOptionWithASpace) {
  OptionsRead const read{ReadOfType<OptionType::kChar>(" -N -A1")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:1"}));
  EXPECT_EQ(read.answer, "Error=5:N");
}

/*!
 * Test that a kChar option right before the next one is answered as without
 * a value, as its '-' starts that option.
 */
TEST(ReadOptionsTest, ReadsTheOptionBehindACharOptionWithoutItsChar) {
  OptionsRead const read{ReadOfType<OptionType::kChar>(" -N-A1")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:1"}));
  EXPECT_EQ(read.answer, "Error=5:N");
}

/*!
 * Test that a kChar option at the end of the line is answered as without a
 * value.
 */
TEST(ReadOptionsTest, AnswersACharOptionAtTheEnd) {
  OptionsRead const read{ReadOfType<OptionType::kChar>(" -N")};

  EXPECT_EQ(read.handed, Handed{});
  EXPECT_EQ(read.answer, "Error=5:N");
}
#endif

}  // namespace
}  // namespace utl_test
