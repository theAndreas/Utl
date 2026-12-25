// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// DecodeUtf8: a code point of a text in flash and in RAM.

#include <Arduino.h>
#include <gtest/gtest.h>
#include <utl/flash_string_view.h>
#include <utl/string_view.h>
#include <utl/utf8.h>

#include <cstddef>
#include <cstdint>

#include "test/support/fixtures/unit/utl/utf8_fixture.h"

namespace utl_test {
namespace {

/*!
 * Test that a sequence gives its code point and moves the position past it,
 * for the least and the largest code point of each length.
 *
 * - Each way a sequence can be wrong is taken too: a byte where none may
 *   stand, one cut short, an overlong form, a surrogate and a code point
 *   beyond Unicode.
 */
TEST_P(DecodeUtf8Test, DecodesTheCodePointAndMovesPastIt) {
  DecodeCase const& sample{GetParam()};
  // The mock's flash is RAM, as F() makes its texts there.
  utl::flash_string_view const text{
      reinterpret_cast<__FlashStringHelper const*>(sample.text)};
  size_t position{0u};

  uint32_t const code_point{utl::DecodeUtf8(text, position)};

  EXPECT_EQ(code_point, sample.code_point);
  EXPECT_EQ(position, sample.length);
}

// Each invalid sequence gives the replacement character and moves one byte
// on, so that the byte after it is decoded on its own.
INSTANTIATE_TEST_SUITE_P(
    Sequences, DecodeUtf8Test,
    testing::Values(
        DecodeCase{"Ascii", "A", 0x41u, 1u},
        DecodeCase{"TheLastAscii", "\x7F", 0x7Fu, 1u},
        DecodeCase{"TwoBytes", "\xC3\xA4", 0xE4u, 2u},
        DecodeCase{"TheFirstOfTwoBytes", "\xC2\x80", 0x80u, 2u},
        DecodeCase{"ThreeBytes", "\xE2\x82\xAC", 0x20ACu, 3u},
        DecodeCase{"TheFirstOfThreeBytes", "\xE0\xA0\x80", 0x800u, 3u},
        DecodeCase{"FourBytes", "\xF0\x9F\x98\x80", 0x1F600u, 4u},
        DecodeCase{"TheFirstOfFourBytes", "\xF0\x90\x80\x80", 0x10000u, 4u},
        DecodeCase{"TheLastOfUnicode", "\xF4\x8F\xBF\xBF", 0x10FFFFu, 4u},
        DecodeCase{"AContinuationAlone", "\x80", utl::kReplacementCharacter,
                   1u},
        DecodeCase{"ALeadOfFiveBytes", "\xF8\x88\x80\x80\x80",
                   utl::kReplacementCharacter, 1u},
        DecodeCase{"TheByteFF", "\xFF", utl::kReplacementCharacter, 1u},
        DecodeCase{"CutAtTheEnd", "\xE2\x82", utl::kReplacementCharacter, 1u},
        DecodeCase{"AnAsciiForAContinuation",
                   "\xC3"
                   "A",
                   utl::kReplacementCharacter, 1u},
        DecodeCase{"AnAsciiForTheFirstOfTwoContinuations",
                   "\xE2"
                   "A\x82",
                   utl::kReplacementCharacter, 1u},
        DecodeCase{"TheOverlongNull", "\xC0\x80", utl::kReplacementCharacter,
                   1u},
        DecodeCase{"TheFirstLeadBeyondUnicode", "\xF5\x80\x80\x80",
                   utl::kReplacementCharacter, 1u},
        DecodeCase{"OverlongTwoBytes", "\xC1\xBF", utl::kReplacementCharacter,
                   1u},
        DecodeCase{"OverlongThreeBytes", "\xE0\x9F\xBF",
                   utl::kReplacementCharacter, 1u},
        DecodeCase{"OverlongFourBytes", "\xF0\x8F\xBF\xBF",
                   utl::kReplacementCharacter, 1u},
        DecodeCase{"ASurrogate", "\xED\xA0\x80", utl::kReplacementCharacter,
                   1u},
        DecodeCase{"TheLastSurrogate", "\xED\xBF\xBF",
                   utl::kReplacementCharacter, 1u},
        DecodeCase{"OneBeforeTheSurrogates", "\xED\x9F\xBF", 0xD7FFu, 3u},
        DecodeCase{"OneBeyondTheSurrogates", "\xEE\x80\x80", 0xE000u, 3u},
        DecodeCase{"BeyondUnicode", "\xF4\x90\x80\x80",
                   utl::kReplacementCharacter, 1u}),
    NameOfDecode);

/*!
 * Test that a start after the 'A' decodes the o with umlaut there, not the
 * text's first character.
 */
TEST(DecodeUtf8Test, DecodesFromThePositionItIsGiven) {
  utl::flash_string_view const text{F("A\xC3\xB6Z")};
  size_t position{1u};

  uint32_t const code_point{utl::DecodeUtf8(text, position)};

  EXPECT_EQ(code_point, 0xF6u);
  EXPECT_EQ(position, 3u);
}

/*!
 * Test that a view that ends inside a sequence of two bytes cuts the sequence
 * at its end, not at the text's '\0' beyond it.
 */
TEST(DecodeUtf8Test, StopsAtTheEndOfTheView) {
  utl::flash_string_view const text{F("\xC3\xA4"), 1u};
  size_t position{0u};

  uint32_t const code_point{utl::DecodeUtf8(text, position)};

  EXPECT_EQ(code_point, utl::kReplacementCharacter);
  EXPECT_EQ(position, 1u);
}

/*!
 * Test that a text in RAM, a utl::string_view, is decoded as one in flash is.
 */
TEST(DecodeUtf8Test, DecodesATextInRam) {
  utl::string_view const text{"A\xC3\xB6Z", 4u};
  size_t position{1u};

  uint32_t const code_point{utl::DecodeUtf8(text, position)};

  EXPECT_EQ(code_point, 0xF6u);
  EXPECT_EQ(position, 3u);
}

/*!
 * Test that a view in RAM that ends inside a sequence of two bytes is cut at
 * its end, as in flash.
 */
TEST(DecodeUtf8Test, StopsAtTheEndOfAViewInRam) {
  utl::string_view const text{"\xC3\xA4", 1u};
  size_t position{0u};

  uint32_t const code_point{utl::DecodeUtf8(text, position)};

  EXPECT_EQ(code_point, utl::kReplacementCharacter);
  EXPECT_EQ(position, 1u);
}

}  // namespace
}  // namespace utl_test
