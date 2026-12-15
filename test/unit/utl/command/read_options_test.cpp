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

#include <cstdint>
#include <string>
#include <vector>

#include "test/support/string_print.h"

namespace utl_test {
namespace {

using utl::Option;
using utl::OptionArgument;
using utl::OptionType;

constexpr utl::array<Option, 4> kOptions PROGMEM{{{'A', OptionType::kUint8},
                                                  {'M', OptionType::kUint8},
                                                  {'S', OptionType::kUint16},
                                                  {'T', OptionType::kText}}};

// An option as it was handed on: its name, the type of its argument and the
// argument, as "A=u8:3".
std::string Describe(OptionArgument const& argument) {
  std::string const name{argument.name, '='};
  if (uint8_t const* const value{argument.value.get_if<uint8_t>()}) {
    return name + "u8:" + std::to_string(*value);
  }
  if (uint16_t const* const value{argument.value.get_if<uint16_t>()}) {
    return name + "u16:" + std::to_string(*value);
  }
  utl::string_view const text{*argument.value.get_if<utl::string_view>()};
  return name + "text:" + std::string(text.data(), text.size());
}

// What ReadOptions() makes of `options`: the options it hands on, and what
// it answers.
struct Read {
  std::vector<std::string> handed;
  std::string answer;
};

Read ReadFrom(utl::string_view options) {
  Read read;
  StringPrint out;
  utl::CommandAnswer answer{out};
  auto record{[&read](OptionArgument const& argument) {
    read.handed.push_back(Describe(argument));
  }};

  utl::ReadOptions(options, utl::flash_span<Option>{kOptions}, record, answer);

  read.answer = out.text;
  return read;
}

using Handed = std::vector<std::string>;

TEST(ReadOptionsTest, HandsOnAnOptionOfAByte) {
  Read const read{ReadFrom(" -A3")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:3"}));
  EXPECT_EQ(read.answer, "");
}

TEST(ReadOptionsTest, HandsOnZero) {
  Read const read{ReadFrom(" -A0")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:0"}));
  EXPECT_EQ(read.answer, "");
}

TEST(ReadOptionsTest, HandsOnAnOptionOfAWord) {
  Read const read{ReadFrom(" -S1000")};

  EXPECT_EQ(read.handed, (Handed{"S=u16:1000"}));
}

TEST(ReadOptionsTest, HandsOnAnOptionOfAText) {
  Read const read{ReadFrom(" -THello, cube")};

  EXPECT_EQ(read.handed, (Handed{"T=text:Hello, cube"}));
}

TEST(ReadOptionsTest, HandsOnTheOptionsInTheirOrder) {
  Read const read{ReadFrom(" -M1 -A3 -S7")};

  EXPECT_EQ(read.handed, (Handed{"M=u8:1", "A=u8:3", "S=u16:7"}));
}

TEST(ReadOptionsTest, ReadsOptionsWithoutASpaceBetween) {
  Read const read{ReadFrom("-A3-M1")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:3", "M=u8:1"}));
}

TEST(ReadOptionsTest, ReadsNoOptionFromNothing) {
  Read const read{ReadFrom("")};

  EXPECT_EQ(read.handed, Handed{});
  EXPECT_EQ(read.answer, "");
}

TEST(ReadOptionsTest, SkipsWhatStandsOutsideAnOption) {
  Read const read{ReadFrom("all of it -A3")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:3"}));
  EXPECT_EQ(read.answer, "");
}

TEST(ReadOptionsTest, SkipsWhatFollowsANumber) {
  Read const read{ReadFrom(" -A3x -M1")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:3", "M=u8:1"}));
  EXPECT_EQ(read.answer, "");
}

TEST(ReadOptionsTest, SkipsAMinusAtTheEnd) {
  Read const read{ReadFrom(" -A3 -")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:3"}));
  EXPECT_EQ(read.answer, "");
}

TEST(ReadOptionsTest, SkipsAMinusBeforeASpace) {
  Read const read{ReadFrom(" -A3 - ")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:3"}));
  EXPECT_EQ(read.answer, "");
}

TEST(ReadOptionsTest, SkipsAMinusBeforeAControlChar) {
  Read const read{ReadFrom(" -\r-A3")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:3"}));
  EXPECT_EQ(read.answer, "");
}

TEST(ReadOptionsTest, SkipsAMinusBeforeAByteAbove127) {
  Read const read{ReadFrom(" -\xB0 -A3")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:3"}));
  EXPECT_EQ(read.answer, "");
}

TEST(ReadOptionsTest, ReadsTheOptionBehindADoubledMinus) {
  Read const read{ReadFrom(" --A3")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:3"}));
  EXPECT_EQ(read.answer, "");
}

TEST(ReadOptionsTest, SkipsAMinusBeforeTheCharAfterTheLastPrinted) {
  Read const read{ReadFrom(" -\x7F -A3")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:3"}));
  EXPECT_EQ(read.answer, "");
}

TEST(ReadOptionsTest, AnswersAnUnknownNameOfTheFirstPrintedChar) {
  Read const read{ReadFrom(" -! -A3")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:3"}));
  EXPECT_EQ(read.answer, "Error=3:!");
}

TEST(ReadOptionsTest, AnswersAnUnknownNameOfAnyPrintableChar) {
  Read const read{ReadFrom(" -~ -A3")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:3"}));
  EXPECT_EQ(read.answer, "Error=3:~");
}

TEST(ReadOptionsTest, ReadsLeadingZeros) {
  Read const read{ReadFrom(" -A007")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:7"}));
}

TEST(ReadOptionsTest, ReadsTheGreatestByte) {
  Read const read{ReadFrom(" -A255")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:255"}));
}

TEST(ReadOptionsTest, ReadsTheGreatestWord) {
  Read const read{ReadFrom(" -S65535")};

  EXPECT_EQ(read.handed, (Handed{"S=u16:65535"}));
}

TEST(ReadOptionsTest, AnswersAByteBeyondItsRange) {
  Read const read{ReadFrom(" -A256 -M1")};

  EXPECT_EQ(read.handed, (Handed{"M=u8:1"}));
  EXPECT_EQ(read.answer, "Error=4:A");
}

TEST(ReadOptionsTest, AnswersAWordBeyondItsRange) {
  Read const read{ReadFrom(" -S65536")};

  EXPECT_EQ(read.handed, Handed{});
  EXPECT_EQ(read.answer, "Error=4:S");
}

TEST(ReadOptionsTest, AnswersANegativeNumberAsBeyondItsRange) {
  Read const read{ReadFrom(" -A-1 -M1")};

  EXPECT_EQ(read.handed, (Handed{"M=u8:1"}));
  EXPECT_EQ(read.answer, "Error=4:A");
}

TEST(ReadOptionsTest, AnswersMinusZeroAsBeyondItsRange) {
  Read const read{ReadFrom(" -A-0")};

  EXPECT_EQ(read.handed, Handed{});
  EXPECT_EQ(read.answer, "Error=4:A");
}

TEST(ReadOptionsTest, AnswersANumberWithoutDigits) {
  Read const read{ReadFrom(" -A -M1")};

  EXPECT_EQ(read.handed, (Handed{"M=u8:1"}));
  EXPECT_EQ(read.answer, "Error=5:A");
}

TEST(ReadOptionsTest, AnswersANumberWithAPlus) {
  Read const read{ReadFrom(" -A+3")};

  EXPECT_EQ(read.handed, Handed{});
  EXPECT_EQ(read.answer, "Error=5:A");
}

TEST(ReadOptionsTest, ReadsTheOptionBehindANumberWithoutDigits) {
  Read const read{ReadFrom("-A-M1")};

  EXPECT_EQ(read.handed, (Handed{"M=u8:1"}));
  EXPECT_EQ(read.answer, "Error=5:A");
}

TEST(ReadOptionsTest, AnswersANumberAtTheEnd) {
  Read const read{ReadFrom(" -A")};

  EXPECT_EQ(read.handed, Handed{});
  EXPECT_EQ(read.answer, "Error=5:A");
}

TEST(ReadOptionsTest, AnswersAnUnknownOption) {
  Read const read{ReadFrom(" -X3")};

  EXPECT_EQ(read.handed, Handed{});
  EXPECT_EQ(read.answer, "Error=3:X");
}

TEST(ReadOptionsTest, ReadsTheOptionRightBehindAnUnknownOne) {
  Read const read{ReadFrom(" -X-A3")};

  EXPECT_EQ(read.handed, (Handed{"A=u8:3"}));
  EXPECT_EQ(read.answer, "Error=3:X");
}

TEST(ReadOptionsTest, AnswersEachErrorInItsOrder) {
  Read const read{ReadFrom(" -X -A -S70000")};

  EXPECT_EQ(read.answer, "Error=3:X Error=5:A Error=4:S");
}

TEST(ReadOptionsTest, EndsATextBeforeTheNextOption) {
  Read const read{ReadFrom(" -THello-A3")};

  EXPECT_EQ(read.handed, (Handed{"T=text:Hello", "A=u8:3"}));
}

TEST(ReadOptionsTest, EndsATextBeforeTheSpacesInFrontOfTheNextOption) {
  Read const read{ReadFrom(" -THello  -A3")};

  EXPECT_EQ(read.handed, (Handed{"T=text:Hello", "A=u8:3"}));
}

TEST(ReadOptionsTest, EndsATextBeforeTheSpacesAtTheEnd) {
  Read const read{ReadFrom(" -THello ")};

  EXPECT_EQ(read.handed, (Handed{"T=text:Hello"}));
}

TEST(ReadOptionsTest, KeepsTheSpacesInFrontOfAText) {
  Read const read{ReadFrom(" -T Hello")};

  EXPECT_EQ(read.handed, (Handed{"T=text: Hello"}));
}

TEST(ReadOptionsTest, HandsOnAnEmptyTextBeforeTheNextOption) {
  Read const read{ReadFrom(" -T-A3")};

  EXPECT_EQ(read.handed, (Handed{"T=text:", "A=u8:3"}));
}

TEST(ReadOptionsTest, HandsOnAnEmptyTextAtTheEnd) {
  Read const read{ReadFrom(" -T")};

  EXPECT_EQ(read.handed, (Handed{"T=text:"}));
  EXPECT_EQ(read.answer, "");
}

TEST(ReadOptionsTest, HandsOnATextOfSpacesAsEmpty) {
  Read const read{ReadFrom(" -T   ")};

  EXPECT_EQ(read.handed, (Handed{"T=text:"}));
}

// A table with a type OptionType does not name, as a table in flash may
// hold one.
constexpr utl::array<Option, 2> kUnnamedType PROGMEM{
    {{'U', static_cast<OptionType>(7)}, {'A', OptionType::kUint8}}};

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
