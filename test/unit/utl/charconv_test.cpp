// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// charconv: integers to text and back, and a float from text.

#include <gtest/gtest.h>
#include <utl/array.h>
#include <utl/charconv.h>
#include <utl/charconv_error.h>
#include <utl/result.h>
#include <utl/status.h>
#include <utl/string_view.h>

#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <system_error>

#include "test/support/fixtures/unit/utl/charconv_fixture.h"

namespace utl_test {
namespace {

using utl::CharconvError;

// Tests 0 and each end of each width; the least of a signed type is the one
// whose value without its minus does not fit the type.
TEST(ToCharsTest, WritesInDecimal) {
  EXPECT_EQ(Written(uint8_t{0}), "0");
  EXPECT_EQ(Written(uint8_t{42}), "42");
  EXPECT_EQ(Written(uint8_t{255}), "255");
  EXPECT_EQ(Written(int8_t{-128}), "-128");
  EXPECT_EQ(Written(int8_t{127}), "127");
  EXPECT_EQ(Written(int16_t{-32768}), "-32768");
  EXPECT_EQ(Written(uint16_t{65535}), "65535");
  EXPECT_EQ(Written(std::numeric_limits<int64_t>::min()),
            "-9223372036854775808");
  EXPECT_EQ(Written(std::numeric_limits<uint64_t>::max()),
            "18446744073709551615");
}

// Tests the least base and the greatest, 2 and 36, and 16 with a minus; and a
// char, which is written as the integer it is.
TEST(ToCharsTest, WritesInAnyBase) {
  EXPECT_EQ(Written(uint8_t{255}, 2), "11111111");
  EXPECT_EQ(Written(uint8_t{255}, 16), "ff");
  EXPECT_EQ(Written(int16_t{-255}, 16), "-ff");
  EXPECT_EQ(Written(uint8_t{35}, 36), "z");
  EXPECT_EQ(Written('A', 10),
            "65");  // a char is an integer, as in the standard
}

// Tests a buffer that just fits and one a char too short, for the digits and
// for the minus.
TEST(ToCharsTest, ValueTooLarge) {
  EXPECT_EQ(Written(uint8_t{255}, 10, 3), "255");  // just fits
  EXPECT_EQ(Written(uint8_t{255}, 10, 2), "error");
  EXPECT_EQ(Written(int8_t{-5}, 10, 1), "error");  // no room after the minus
  EXPECT_EQ(Written(int8_t{-5}, 10, 0), "error");  // no room for the minus
  utl::array<char, 2> buffer{};
  EXPECT_EQ(utl::to_chars(buffer.data(), buffer.data() + 2, 100).status(),
            CharconvError::kValueTooLarge);
}

// Tests a base one below the least, 2, and one above the greatest, 36.
TEST(ToCharsTest, InvalidBase) {
  utl::array<char, 4> buffer{};
  EXPECT_EQ(utl::to_chars(buffer.data(), buffer.data() + 4, 1, 1).status(),
            CharconvError::kInvalidArgument);
  EXPECT_EQ(utl::to_chars(buffer.data(), buffer.data() + 4, 1, 37).status(),
            CharconvError::kInvalidArgument);
}

// The call of a sketch with a char array, which the span overload would take
// as well, T being char*; clang found the two equally good.
TEST(ToCharsTest, IntoACharArrayTakesTheFirstOverload) {
  char buffer[4]{};  // NOLINT(modernize-avoid-c-arrays)
  utl::Result<char*> const end{utl::to_chars(buffer, buffer + 4, 42)};
  ASSERT_TRUE(end.IsOk());
  EXPECT_EQ(std::string(buffer, end.value()), "42");
}

// Tests the overload of a span, which gives the text it wrote rather than its
// end, in two bases, and an error where the text does not fit.
TEST(ToCharsTest, IntoASpanGivesTheText) {
  utl::array<char, 6> buffer{};
  EXPECT_EQ(utl::to_chars(buffer, -273).ValueOr("x"), "-273");
  EXPECT_EQ(utl::to_chars(buffer, 0x1f, 16).ValueOr("x"), "1f");
  EXPECT_EQ(utl::to_chars(buffer, 1234567).status(),
            CharconvError::kValueTooLarge);
}

// Tests each end of each width, leading zeros and minus zero, and a number
// that more text follows, of which the comma is not taken.
TEST(FromCharsTest, ReadsAndStopsAfterTheDigits) {
  Read<uint8_t> const read{ReadFrom<uint8_t>("42,7")};
  EXPECT_TRUE(read.status.IsOk());
  EXPECT_EQ(read.value, 42);
  EXPECT_EQ(read.taken, 2u);
  EXPECT_EQ(ReadFrom<int8_t>("-128").value, -128);
  EXPECT_EQ(ReadFrom<int8_t>("127").value, 127);
  EXPECT_EQ(ReadFrom<uint16_t>("65535").value, 65535);
  EXPECT_EQ(ReadFrom<int64_t>("-9223372036854775808").value,
            std::numeric_limits<int64_t>::min());
  EXPECT_EQ(ReadFrom<uint64_t>("18446744073709551615").value,
            std::numeric_limits<uint64_t>::max());
  EXPECT_EQ(ReadFrom<int>("007").value, 7);
  EXPECT_EQ(ReadFrom<int>("-0").value, 0);
}

// Tests base 16 in either case, base 2, where a digit beyond the base ends the
// number, and base 36; and "0x", which is no prefix.
TEST(FromCharsTest, ReadsInAnyBase) {
  EXPECT_EQ(ReadFrom<uint8_t>("ff", 16).value, 255);
  EXPECT_EQ(ReadFrom<uint8_t>("FF", 16).value, 255);  // either case
  EXPECT_EQ(ReadFrom<uint8_t>("1012", 2).value, 5);   // stops at the 2
  EXPECT_EQ(ReadFrom<uint8_t>("1012", 2).taken, 3u);
  EXPECT_EQ(ReadFrom<uint8_t>("z", 36).value, 35);
  // "0x" is no prefix: the 0 is read, and it stops at the x.
  EXPECT_EQ(ReadFrom<uint8_t>("0x1f", 16).taken, 1u);
}

// Tests texts where no number begins: empty, a sign alone, a plus, a space,
// a letter, and chars beyond 'Z' and 'z'.
TEST(FromCharsTest, InvalidArgumentLeavesTheValue) {
  for (char const* text : {"", "-", "+1", " 1", "x", "-x", "[", "~"}) {
    Read<int> const read{ReadFrom<int>(text)};
    EXPECT_EQ(read.status, CharconvError::kInvalidArgument) << text;
    EXPECT_EQ(read.value, 7) << text;
  }
}

// As the standard: at the first char, where no number begins.
TEST(FromCharsTest, InvalidArgumentEndsAtTheFirstChar) {
  for (char const* text : {"", "-", "+1", " 1", "x", "-x", "[", "~"}) {
    EXPECT_EQ(ReadFrom<int>(text).taken, 0u) << text;
  }
  EXPECT_EQ(ReadFrom<uint8_t>("-1").taken, 0u);
  EXPECT_EQ(ReadFrom<uint8_t>("1", 37).taken, 0u);
}

// Tests a minus before a number of an unsigned type, and a base one below the
// least and one above the greatest.
TEST(FromCharsTest, NoMinusForAnUnsignedAndNoBadBase) {
  // As in the standard.
  EXPECT_EQ(ReadFrom<uint8_t>("-1").status, CharconvError::kInvalidArgument);
  EXPECT_EQ(ReadFrom<uint8_t>("1", 1).status, CharconvError::kInvalidArgument);
  EXPECT_EQ(ReadFrom<uint8_t>("1", 37).status, CharconvError::kInvalidArgument);
}

// Tests numbers just beyond what a uint8_t holds, and far beyond, past what
// even a uint64_t holds.
TEST(FromCharsTest, OutOfRangeLeavesTheValue) {
  for (char const* text : {"256", "1000", "99999999999999999999"}) {
    Read<uint8_t> const read{ReadFrom<uint8_t>(text)};
    EXPECT_EQ(read.status, CharconvError::kOutOfRange) << text;
    EXPECT_EQ(read.value, 7) << text;
  }
}

// As the standard: behind every digit of the number, which a parser needs to
// go on behind it.
TEST(FromCharsTest, OutOfRangeEndsBehindTheDigits) {
  struct Case {
    char const* text;
    uint8_t base;
    size_t taken;
  };
  for (Case const& unsigned_case :
       {Case{"1000,7", 10, 4u}, Case{"99999999999999999999", 10, 20u},
        Case{"1ff0g", 16, 4u}, Case{"1000000002", 2, 9u},
        Case{"zzz", 36, 3u}}) {
    Read<uint8_t> const read{
        ReadFrom<uint8_t>(unsigned_case.text, unsigned_case.base)};
    EXPECT_EQ(read.status, CharconvError::kOutOfRange) << unsigned_case.text;
    EXPECT_EQ(read.taken, unsigned_case.taken) << unsigned_case.text;
  }
  Read<int8_t> const below{ReadFrom<int8_t>("-129x")};
  EXPECT_EQ(below.status, CharconvError::kOutOfRange);
  EXPECT_EQ(below.taken, 4u);
  Read<int8_t> const above{ReadFrom<int8_t>("128x")};
  EXPECT_EQ(above.status, CharconvError::kOutOfRange);
  EXPECT_EQ(above.taken, 3u);
  Read<int32_t> const wide{ReadFrom<int32_t>("2147483648,")};
  EXPECT_EQ(wide.status, CharconvError::kOutOfRange);
  EXPECT_EQ(wide.taken, 10u);
}

// Tests the first value beyond either end of a signed type, and beyond the
// greatest of an unsigned one, in base 2 and of the widest type.
TEST(FromCharsTest, OutOfRangeAtEachEnd) {
  EXPECT_EQ(ReadFrom<int8_t>("128").status, CharconvError::kOutOfRange);
  EXPECT_EQ(ReadFrom<int8_t>("-129").status, CharconvError::kOutOfRange);
  EXPECT_EQ(ReadFrom<uint8_t>("100000000", 2).status,
            CharconvError::kOutOfRange);
  EXPECT_EQ(ReadFrom<uint64_t>("18446744073709551616").status,
            CharconvError::kOutOfRange);
}

// Tests two numbers read off one line in turn, as a parser reads them, and a
// text that is no number and one out of range, which leave the view.
TEST(FromCharsTest, FromAStringViewTakesWhatItReads) {
  utl::string_view line{"42,-7"};
  EXPECT_EQ(utl::from_chars<uint8_t>(line).ValueOr(0), 42);
  EXPECT_EQ(line, ",-7");
  line.remove_prefix(1);
  EXPECT_EQ(utl::from_chars<int8_t>(line).ValueOr(0), -7);
  EXPECT_TRUE(line.empty());

  // On an error the view stays as it is.
  utl::string_view rest{"x1"};
  EXPECT_EQ(utl::from_chars<int>(rest).status(),
            CharconvError::kInvalidArgument);
  EXPECT_EQ(rest, "x1");
  utl::string_view large{"300"};
  EXPECT_EQ(utl::from_chars<uint8_t>(large).status(),
            CharconvError::kOutOfRange);
  EXPECT_EQ(large, "300");
}

// Tests a number with and without a fraction or an integer part, and where a
// comma or a second point follows it, which is not taken.
TEST(FromCharsFloatTest, ReadsAFixedNumberAndStops) {
  Read<float> const fraction{ReadFloat("1.5,7")};
  EXPECT_TRUE(fraction.status.IsOk());
  EXPECT_EQ(fraction.value, 1.5F);
  EXPECT_EQ(fraction.taken, 3u);
  EXPECT_EQ(ReadFloat("-0.25").value, -0.25F);
  EXPECT_EQ(ReadFloat("42").value, 42.0F);
  EXPECT_EQ(ReadFloat("007").value, 7.0F);
  EXPECT_EQ(ReadFloat(".5").value, 0.5F);
  EXPECT_EQ(ReadFloat("5.").value, 5.0F);
  EXPECT_EQ(ReadFloat("5.").taken, 2u);
  Read<float> const second_point{ReadFloat("1.5.3")};
  EXPECT_EQ(second_point.value, 1.5F);
  EXPECT_EQ(second_point.taken, 3u);
  EXPECT_EQ(ReadFloat("3.14159").value, Standard("3.14159"));
  EXPECT_EQ(ReadFloat("0.1").value, 0.1F);
}

// Tests an exponent with an e in either case, with a sign and without, and
// one that more text follows.
TEST(FromCharsFloatTest, ReadsAnExponent) {
  EXPECT_EQ(ReadFloat("1e3").value, 1000.0F);
  EXPECT_EQ(ReadFloat("2.5E-2").value, 0.025F);
  EXPECT_EQ(ReadFloat("1e+2").value, 100.0F);
  EXPECT_EQ(ReadFloat("-.5e1").value, -5.0F);
  EXPECT_EQ(ReadFloat("1e3").taken, 3u);
  Read<float> const followed{ReadFloat("1e3,7")};
  EXPECT_EQ(followed.value, 1000.0F);
  EXPECT_EQ(followed.taken, 3u);
}

// Tests an e with no digit behind it, or a sign alone, where the number ends
// before the e, as in the standard.
TEST(FromCharsFloatTest, AnExponentWithoutDigitsIsNotRead) {
  EXPECT_EQ(ReadFloat("1e").taken, 1u);
  EXPECT_EQ(ReadFloat("1e+").taken, 1u);
  EXPECT_EQ(ReadFloat("1E-").taken, 1u);
  EXPECT_EQ(ReadFloat("1ex").taken, 1u);
  Read<float> const sign_only{ReadFloat("1e+x")};
  EXPECT_EQ(sign_only.value, 1.0F);
  EXPECT_EQ(sign_only.taken, 1u);
}

// Tests texts that are no decimal number: empty, a sign or a point alone, a
// plus, a space, an exponent alone, inf, nan, and hex.
TEST(FromCharsFloatTest, NothingButADecimalNumber) {
  EXPECT_EQ(ReadFloat("").status, CharconvError::kInvalidArgument);
  EXPECT_EQ(ReadFloat("-").status, CharconvError::kInvalidArgument);
  EXPECT_EQ(ReadFloat(".").status, CharconvError::kInvalidArgument);
  EXPECT_EQ(ReadFloat("-.").status, CharconvError::kInvalidArgument);
  EXPECT_EQ(ReadFloat("+1").status, CharconvError::kInvalidArgument);
  EXPECT_EQ(ReadFloat(" 1").status, CharconvError::kInvalidArgument);
  EXPECT_EQ(ReadFloat("e5").status, CharconvError::kInvalidArgument);
  EXPECT_EQ(ReadFloat(".e5").status, CharconvError::kInvalidArgument);
  // The standard reads these two, which no sketch reads off a line.
  EXPECT_EQ(ReadFloat("inf").status, CharconvError::kInvalidArgument);
  Read<float> const nan{ReadFloat("nan")};
  EXPECT_EQ(nan.status, CharconvError::kInvalidArgument);
  EXPECT_EQ(nan.value, 7.0F);
  // As std::from_chars(): the 0 is a number, and the x ends it.
  EXPECT_EQ(ReadFloat("0x1p3").taken, 1u);
}

// Tests an end of the text that lies within the number, before its exponent,
// and at its start.
TEST(FromCharsFloatTest, ReadsNoFurtherThanLast) {
  EXPECT_EQ(ReadFloat("123", 2).value, 12.0F);
  Read<float> const before_exponent{ReadFloat("1.5e3", 4)};
  EXPECT_EQ(before_exponent.value, 1.5F);
  EXPECT_EQ(before_exponent.taken, 3u);
  EXPECT_EQ(ReadFloat("1.5e3", 0).status, CharconvError::kInvalidArgument);
}

// Tests numbers beyond the greatest float on either side, just and far, and
// one below it, which the standard reads.
TEST(FromCharsFloatTest, OutOfRangeLeavesTheValue) {
  Read<float> const large{ReadFloat("1e39")};
  EXPECT_EQ(large.status, CharconvError::kOutOfRange);
  EXPECT_EQ(large.value, 7.0F);
  EXPECT_EQ(ReadFloat("-1e39").status, CharconvError::kOutOfRange);
  EXPECT_EQ(ReadFloat("3.5e38").status, CharconvError::kOutOfRange);
  EXPECT_EQ(ReadFloat("1e99999999999").status, CharconvError::kOutOfRange);
  EXPECT_EQ(ReadFloat("3.4e38").value, Standard("3.4e38"));
}

// As the standard: behind the whole number, its exponent included.
TEST(FromCharsFloatTest, OutOfRangeEndsBehindTheNumber) {
  struct Case {
    char const* text;
    size_t taken;
  };
  for (Case const& out_of_range : {Case{"1e39,7", 4u}, Case{"-1.5e-46x", 8u},
                                   Case{"1e99999999999", 13u}}) {
    Read<float> const read{ReadFloat(out_of_range.text)};
    EXPECT_EQ(read.status, CharconvError::kOutOfRange) << out_of_range.text;
    EXPECT_EQ(read.taken, out_of_range.taken) << out_of_range.text;
  }
}

// As the standard: at the first char, where no number begins.
TEST(FromCharsFloatTest, InvalidArgumentEndsAtTheFirstChar) {
  for (char const* text : {"x", "-", ".", "-.e1"}) {
    Read<float> const read{ReadFloat(text)};
    EXPECT_EQ(read.status, CharconvError::kInvalidArgument) << text;
    EXPECT_EQ(read.taken, 0u) << text;
  }
}

// At the small end: the least normal float, a subnormal one, the least of
// those, and what rounds to 0, as the standard reads them.
TEST(FromCharsFloatTest, TheSmallEnd) {
  EXPECT_EQ(ReadFloat("1.17549435e-38").value, Standard("1.17549435e-38"));
  EXPECT_EQ(ReadFloat("1.1754942e-38").value, Standard("1.1754942e-38"));
  EXPECT_EQ(ReadFloat("1e-40").value, Standard("1e-40"));
  EXPECT_EQ(ReadFloat("-1.4e-45").value, Standard("-1.4e-45"));
  Read<float> const vanished{ReadFloat("1e-46")};
  EXPECT_EQ(vanished.status, CharconvError::kOutOfRange);
  EXPECT_EQ(vanished.value, 7.0F);
  EXPECT_EQ(ReadFloat("-1e-50").status, CharconvError::kOutOfRange);
  EXPECT_EQ(ReadFloat("1e-99999999999").status, CharconvError::kOutOfRange);
}

// Tests a 0 with an exponent that would take any other number out of range,
// minus zero, which keeps its sign, and a 0 of 10000 digits.
TEST(FromCharsFloatTest, ZeroWhateverItsExponent) {
  Read<float> const zero{ReadFloat("0e999999999")};
  EXPECT_TRUE(zero.status.IsOk());
  EXPECT_EQ(zero.value, 0.0F);
  Read<float> const negative{ReadFloat("-0.000")};
  EXPECT_EQ(negative.value, 0.0F);
  EXPECT_TRUE(std::signbit(negative.value));
  EXPECT_EQ(ReadFloat("0." + std::string(10000, '0')).value, 0.0F);
}

// Tests thousands of zeros before or behind a 1, which its exponent cancels,
// and pi to 50 digits, far more than a float holds.
TEST(FromCharsFloatTest, ReadsAnyNumberOfDigits) {
  std::string const zeros(4990, '0');
  std::string const small{"0." + zeros + "1e4991"};
  EXPECT_EQ(ReadFloat(small).value, 1.0F);
  EXPECT_EQ(ReadFloat(small).taken, small.size());
  EXPECT_EQ(ReadFloat("1" + zeros + "e-4990").value, 1.0F);
  std::string const pi{"3.14159265358979323846264338327950288419716939937510"};
  EXPECT_EQ(ReadFloat(pi).value, Standard(pi));
  EXPECT_EQ(ReadFloat(pi).taken, pi.size());
}

// A dropped digit that is not 0 still rounds: 16777217 lies halfway between
// two floats, and what follows it decides.
TEST(FromCharsFloatTest, DigitsBehindTheTwentiethRound) {
  std::string const above{"16777217.0000000000000000001"};
  EXPECT_EQ(ReadFloat(above).value, Standard(above));
  EXPECT_EQ(ReadFloat(above).value, 16777218.0F);
  EXPECT_EQ(ReadFloat("16777217.0000000000000000000").value, 16777216.0F);
}

// 4999 digits between the point and the first significant one are read, on
// either side of it, and one more is out of range, whatever the exponent.
TEST(FromCharsFloatTest, TheDigitsBetweenThePointAndTheFirstOne) {
  std::string const zeros(4999, '0');
  EXPECT_EQ(ReadFloat("0." + zeros + "1e5000").value, 1.0F);
  std::string const beyond{"0." + zeros + "01e5001,7"};
  Read<float> const read_beyond{ReadFloat(beyond)};
  EXPECT_EQ(read_beyond.status, CharconvError::kOutOfRange);
  EXPECT_EQ(read_beyond.taken, beyond.size() - 2u);  // behind its exponent
  EXPECT_EQ(ReadFloat("1" + zeros + "e-4999").value, 1.0F);
  EXPECT_EQ(ReadFloat("1" + zeros + "0e-5000").status,
            CharconvError::kOutOfRange);
  // Counted from the first digit, not from the twentieth, where it has more.
  std::string const twenty{"0." + std::string(4985, '0') +
                           "12345678901234567890e4990"};
  EXPECT_EQ(ReadFloat(twenty).value, Standard(twenty));
}

/*
 * Tests 64 floats of every exponent, normal and subnormal, printed and read
 * back as the standard reads them:
 * - with the nine digits that tell any two floats apart;
 * - with fewer digits, and with more, where the text lies between floats.
 */
TEST(FromCharsFloatTest, ReadsEveryExponentAsTheStandard) {
  auto const reads_as_the_standard{[](int exponent) {
    for (uint32_t step{0}; step < 64u; ++step) {
      float const mantissa{
          1.0F + (static_cast<float>(step * 104729u % 8388608u) / 8388608.0F)};
      float const value{std::ldexp(mantissa, exponent)};
      for (int const digits : {9, 6, 12}) {
        utl::array<char, 40> text{};
        std::to_chars_result const written{
            std::to_chars(text.data(), text.data() + text.size() - 1, value,
                          std::chars_format::scientific, digits - 1)};
        ASSERT_EQ(written.ec, std::errc{});
        std::string const number{text.data()};
        float standard{0.0F};
        std::from_chars_result const read_by_standard{std::from_chars(
            number.data(), number.data() + number.size(), standard)};
        Read<float> const read{ReadFloat(number)};
        ASSERT_EQ(read.status.IsOk(), read_by_standard.ec == std::errc{})
            << number;
        ASSERT_EQ(read.value, read.status.IsOk() ? standard : 7.0F) << number;
      }
    }
  }};
  for (int exponent{-150}; exponent <= 127; ++exponent) {
    reads_as_the_standard(exponent);
  }
}

// Every value of a type of up to 16 bits, in each base that matters on a
// panel, written and read back.
template <typename T>
void RoundTrip(uint8_t base) {
  using Limits = std::numeric_limits<T>;
  // Sign-extended on purpose: every value of T, as an int64_t.
  // NOLINTNEXTLINE(bugprone-signed-char-misuse)
  for (int64_t i{Limits::min()}; i <= Limits::max(); ++i) {
    T const value{static_cast<T>(i)};
    utl::array<char, 20> buffer{};
    char* const end{
        utl::to_chars(buffer.data(), buffer.data() + buffer.size(), value, base)
            .value()};
    T back{};
    ASSERT_EQ(utl::from_chars(buffer.data(), end, back, base).ptr, end);
    ASSERT_EQ(back, value) << i << " base " << base;
  }
}

// Tests each integer type of 8 and 16 bits, signed and unsigned, in the least
// base, the greatest, and the two a sketch shows.
TEST(CharconvTest, RoundTripsEveryValue) {
  for (uint8_t const base :
       {uint8_t{2}, uint8_t{10}, uint8_t{16}, uint8_t{36}}) {
    RoundTrip<int8_t>(base);
    RoundTrip<uint8_t>(base);
    RoundTrip<int16_t>(base);
    RoundTrip<uint16_t>(base);
  }
}

}  // namespace
}  // namespace utl_test
