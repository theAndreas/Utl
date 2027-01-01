// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// charconv: integers to text and back, and a float from text.

#include <gtest/gtest.h>
#include <utl/array.h>
#include <utl/charconv.h>
#include <utl/result.h>
#include <utl/status.h>
#include <utl/string_view.h>

#include <charconv>
#include <cmath>
#include <cstdint>
#include <limits>
#include <string>
#include <system_error>

#include "test/support/case_name.h"
#include "test/support/fixtures/unit/utl/charconv_fixture.h"

namespace utl_test {
namespace {

/*!
 * Test that to_chars() writes 0 and each end of each width in decimal, the
 * least of a signed type among them, whose value without its minus does not fit
 * the type.
 */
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

/*!
 * Test that to_chars() writes in the least base and the greatest, 2 and 36, and
 * in 16 with a minus, and that it writes a char as the integer it is.
 */
TEST(ToCharsTest, WritesInAnyBase) {
  EXPECT_EQ(Written(uint8_t{255}, 2), "11111111");
  EXPECT_EQ(Written(uint8_t{255}, 16), "ff");
  EXPECT_EQ(Written(int16_t{-255}, 16), "-ff");
  EXPECT_EQ(Written(uint8_t{35}, 36), "z");
  EXPECT_EQ(Written('A', 10),
            "65");  // A char is an integer, as in the standard
}

/*!
 * Test that to_chars() writes into a buffer that just fits, and fails with
 * kValueTooLarge where it is a char too short, for the digits and for the
 * minus.
 */
TEST(ToCharsTest, ValueTooLarge) {
  EXPECT_EQ(Written(uint8_t{255}, 10, 3), "255");  // Just fits
  EXPECT_EQ(Written(uint8_t{255}, 10, 2), "error");
  EXPECT_EQ(Written(int8_t{-5}, 10, 1), "error");  // No room after the minus
  EXPECT_EQ(Written(int8_t{-5}, 10, 0), "error");  // No room for the minus
  utl::array<char, 2> buffer{};
  EXPECT_EQ(utl::to_chars(buffer.data(), buffer.data() + 2, 100).status(),
            CharconvError::kValueTooLarge);
}

/*!
 * Test that to_chars() refuses a base one below the least, 2, and one above the
 * greatest, 36.
 */
TEST(ToCharsTest, InvalidBase) {
  utl::array<char, 4> buffer{};
  EXPECT_EQ(utl::to_chars(buffer.data(), buffer.data() + 4, 1, 1).status(),
            CharconvError::kInvalidArgument);
  EXPECT_EQ(utl::to_chars(buffer.data(), buffer.data() + 4, 1, 37).status(),
            CharconvError::kInvalidArgument);
}

/*!
 * Test that the call of a sketch with a char array, which the span overload
 * would take as well, T being char*, takes the overload of two pointers, where
 * clang found the two equally good.
 */
TEST(ToCharsTest, IntoACharArrayTakesTheFirstOverload) {
  char buffer[4]{};  // NOLINT(modernize-avoid-c-arrays)
  utl::Result<char*> const end{utl::to_chars(buffer, buffer + 4, 42)};
  ASSERT_TRUE(end.IsOk());
  EXPECT_EQ(std::string(buffer, end.value()), "42");
}

/*!
 * Test that the overload of a span gives the text it wrote rather than its end,
 * in two bases, and an error where the text does not fit.
 */
TEST(ToCharsTest, IntoASpanGivesTheText) {
  utl::array<char, 6> buffer{};
  EXPECT_EQ(utl::to_chars(buffer, -273).ValueOr("x"), "-273");
  EXPECT_EQ(utl::to_chars(buffer, 0x1f, 16).ValueOr("x"), "1f");
  EXPECT_EQ(utl::to_chars(buffer, 1234567).status(),
            CharconvError::kValueTooLarge);
}

/*!
 * Test that from_chars() reads each end of each width, leading zeros and minus
 * zero, and that of a number that more text follows it does not take the comma.
 */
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

/*!
 * Test that from_chars() reads base 16 in either case, base 2, where a digit
 * beyond the base ends the number, and base 36, and that it takes "0x" for no
 * prefix.
 */
TEST(FromCharsTest, ReadsInAnyBase) {
  EXPECT_EQ(ReadFrom<uint8_t>("ff", 16).value, 255);
  EXPECT_EQ(ReadFrom<uint8_t>("FF", 16).value, 255);  // Either case
  EXPECT_EQ(ReadFrom<uint8_t>("1012", 2).value, 5);   // Stops at the 2
  EXPECT_EQ(ReadFrom<uint8_t>("1012", 2).taken, 3u);
  EXPECT_EQ(ReadFrom<uint8_t>("z", 36).value, 35);
  // "0x" is no prefix: the 0 is read, and it stops at the x.
  EXPECT_EQ(ReadFrom<uint8_t>("0x1f", 16).taken, 1u);
}

/*!
 * Test that a text where no number begins is an invalid argument and leaves
 * the value as it was.
 */
TEST_P(FromCharsInvalidArgumentTest, LeavesTheValue) {
  Read<int> const read{ReadFrom<int>(GetParam().text)};

  EXPECT_EQ(read.status, CharconvError::kInvalidArgument);
  EXPECT_EQ(read.value, 7);
}

/*!
 * Test that from_chars() ends an invalid argument at the first char, where no
 * number begins, as the standard does.
 */
TEST_P(FromCharsInvalidArgumentTest, EndsAtTheFirstChar) {
  EXPECT_EQ(ReadFrom<int>(GetParam().text).taken, 0u);
}

// Empty, a sign alone, a plus, a space, a letter, and chars beyond 'Z' and 'z'.
INSTANTIATE_TEST_SUITE_P(
    NoNumber, FromCharsInvalidArgumentTest,
    ::testing::Values(TextCase{"Empty", ""}, TextCase{"MinusAlone", "-"},
                      TextCase{"Plus", "+1"}, TextCase{"Space", " 1"},
                      TextCase{"Letter", "x"}, TextCase{"MinusLetter", "-x"},
                      TextCase{"BeyondCapitalZ", "["},
                      TextCase{"BeyondSmallZ", "~"}),
    CaseName{});

/*!
 * Test that from_chars() ends a minus before an unsigned type, and a base
 * beyond the greatest, at the first char.
 */
TEST(FromCharsTest, MinusOfAnUnsignedAndABadBaseEndAtTheFirstChar) {
  EXPECT_EQ(ReadFrom<uint8_t>("-1").taken, 0u);
  EXPECT_EQ(ReadFrom<uint8_t>("1", 37).taken, 0u);
}

/*!
 * Test that from_chars() refuses a minus before a number of an unsigned type,
 * and a base one below the least and one above the greatest.
 */
TEST(FromCharsTest, NoMinusForAnUnsignedAndNoBadBase) {
  // As in the standard.
  EXPECT_EQ(ReadFrom<uint8_t>("-1").status, CharconvError::kInvalidArgument);
  EXPECT_EQ(ReadFrom<uint8_t>("1", 1).status, CharconvError::kInvalidArgument);
  EXPECT_EQ(ReadFrom<uint8_t>("1", 37).status, CharconvError::kInvalidArgument);
}

/*!
 * Test that a number beyond what a uint8_t holds is out of range and leaves the
 * value as it was.
 */
TEST_P(FromCharsOutOfRangeTest, LeavesTheValue) {
  Read<uint8_t> const read{ReadFrom<uint8_t>(GetParam().text)};

  EXPECT_EQ(read.status, CharconvError::kOutOfRange);
  EXPECT_EQ(read.value, 7);
}

// Just beyond a uint8_t, far beyond, and past what even a uint64_t holds.
INSTANTIATE_TEST_SUITE_P(BeyondAByte, FromCharsOutOfRangeTest,
                         ::testing::Values(TextCase{"JustBeyond", "256"},
                                           TextCase{"FarBeyond", "1000"},
                                           TextCase{"BeyondAUint64",
                                                    "99999999999999999999"}),
                         CaseName{});

/*!
 * Test that from_chars() ends a number out of range of a uint8_t behind its
 * every digit, in each base, as the standard does, which a parser needs to go
 * on behind it.
 */
TEST_P(FromCharsOutOfRangeEndTest, EndsBehindTheDigits) {
  Read<uint8_t> const read{ReadFrom<uint8_t>(GetParam().text, GetParam().base)};

  EXPECT_EQ(read.status, CharconvError::kOutOfRange);
  EXPECT_EQ(read.taken, GetParam().taken);
}

INSTANTIATE_TEST_SUITE_P(
    BeyondAByte, FromCharsOutOfRangeEndTest,
    ::testing::Values(OutOfRangeCase{"Decimal", "1000,7", 10, 4u},
                      OutOfRangeCase{"BeyondAUint64", "99999999999999999999",
                                     10, 20u},
                      OutOfRangeCase{"Hexadecimal", "1ff0g", 16, 4u},
                      OutOfRangeCase{"Binary", "1000000002", 2, 9u},
                      OutOfRangeCase{"Base36", "zzz", 36, 3u}),
    CaseName{});

/*!
 * Test that from_chars() ends a number out of range of a signed type behind its
 * every digit, below and above, and of the widest type.
 */
TEST(FromCharsTest, OutOfRangeOfASignedTypeEndsBehindTheDigits) {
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

/*!
 * Test that the first value beyond either end of a signed type, and beyond the
 * greatest of an unsigned one, in base 2 and of the widest type, is out of
 * range.
 */
TEST(FromCharsTest, OutOfRangeAtEachEnd) {
  EXPECT_EQ(ReadFrom<int8_t>("128").status, CharconvError::kOutOfRange);
  EXPECT_EQ(ReadFrom<int8_t>("-129").status, CharconvError::kOutOfRange);
  EXPECT_EQ(ReadFrom<uint8_t>("100000000", 2).status,
            CharconvError::kOutOfRange);
  EXPECT_EQ(ReadFrom<uint64_t>("18446744073709551616").status,
            CharconvError::kOutOfRange);
}

/*!
 * Test that two numbers are read off one line in turn, as a parser reads them,
 * and that a text that is no number and one out of range leave the view as it
 * is.
 */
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

/*!
 * Test that a text that is a number and nothing else is read, in the width of
 * its type, and a float as well.
 */
TEST(ParseNumberTest, ReadsATextThatIsANumber) {
  EXPECT_EQ(utl::ParseNumber<uint16_t>("65535").ValueOr(0), 65535u);
  EXPECT_EQ(utl::ParseNumber<int8_t>("-128").ValueOr(0), -128);
  EXPECT_EQ(utl::ParseNumber<float>("2.5e-1").ValueOr(0.0F), 0.25F);
}

/*!
 * Test that a char in front of the number or behind it, a minus of an unsigned
 * type and an empty text are no number.
 */
TEST_P(ParseNumberInvalidArgumentTest, ReadsNothingElse) {
  EXPECT_EQ(utl::ParseNumber<uint8_t>(GetParam().text).status(),
            CharconvError::kInvalidArgument);
}

INSTANTIATE_TEST_SUITE_P(NotANumberAlone, ParseNumberInvalidArgumentTest,
                         ::testing::Values(TextCase{"LetterBehind", "7a"},
                                           TextCase{"SpaceBehind", "7 "},
                                           TextCase{"SpaceInFront", " 7"},
                                           TextCase{"Letter", "x"},
                                           TextCase{"MinusOfAnUnsigned", "-1"},
                                           TextCase{"Empty", ""}),
                         CaseName{});

/*!
 * Test that a number too large for its type is out of range, but that with a
 * char behind it the text is no number, whatever its size.
 */
TEST(ParseNumberTest, TellsANumberOutOfRangeFromNone) {
  EXPECT_EQ(utl::ParseNumber<uint8_t>("256").status(),
            CharconvError::kOutOfRange);
  EXPECT_EQ(utl::ParseNumber<uint8_t>("256a").status(),
            CharconvError::kInvalidArgument);
}

/*!
 * Test that a float is read with and without a fraction or an integer part, and
 * that a comma or a second point that follows it is not taken.
 */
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

/*!
 * Test that an exponent is read with an e in either case, with a sign and
 * without, and where more text follows it.
 */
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

/*!
 * Test that where an e has no digit behind it, or a sign alone, the number ends
 * before the e, as in the standard.
 */
TEST(FromCharsFloatTest, AnExponentWithoutDigitsIsNotRead) {
  EXPECT_EQ(ReadFloat("1e").taken, 1u);
  EXPECT_EQ(ReadFloat("1e+").taken, 1u);
  EXPECT_EQ(ReadFloat("1E-").taken, 1u);
  EXPECT_EQ(ReadFloat("1ex").taken, 1u);
  Read<float> const sign_only{ReadFloat("1e+x")};
  EXPECT_EQ(sign_only.value, 1.0F);
  EXPECT_EQ(sign_only.taken, 1u);
}

/*!
 * Test that texts that are no decimal number are an invalid argument: empty, a
 * sign or a point alone, a plus, a space, an exponent alone, inf and nan; and
 * that of hex only the 0 is read.
 */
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

/*!
 * Test that an end of the text that lies within the number, before its
 * exponent, or at its start ends the number there.
 */
TEST(FromCharsFloatTest, ReadsNoFurtherThanLast) {
  EXPECT_EQ(ReadFloat("123", 2).value, 12.0F);
  Read<float> const before_exponent{ReadFloat("1.5e3", 4)};
  EXPECT_EQ(before_exponent.value, 1.5F);
  EXPECT_EQ(before_exponent.taken, 3u);
  EXPECT_EQ(ReadFloat("1.5e3", 0).status, CharconvError::kInvalidArgument);
}

/*!
 * Test that numbers beyond the greatest float on either side, just and far, are
 * out of range and leave the value, and that one below it is read as the
 * standard reads it.
 */
TEST(FromCharsFloatTest, OutOfRangeLeavesTheValue) {
  Read<float> const large{ReadFloat("1e39")};
  EXPECT_EQ(large.status, CharconvError::kOutOfRange);
  EXPECT_EQ(large.value, 7.0F);
  EXPECT_EQ(ReadFloat("-1e39").status, CharconvError::kOutOfRange);
  EXPECT_EQ(ReadFloat("3.5e38").status, CharconvError::kOutOfRange);
  EXPECT_EQ(ReadFloat("1e99999999999").status, CharconvError::kOutOfRange);
  EXPECT_EQ(ReadFloat("3.4e38").value, Standard("3.4e38"));
}

/*!
 * Test that from_chars() of a float ends a number out of range behind the
 * whole number, its exponent included, as the standard does.
 */
TEST_P(FromCharsFloatOutOfRangeTest, EndsBehindTheNumber) {
  Read<float> const read{ReadFloat(GetParam().text)};

  EXPECT_EQ(read.status, CharconvError::kOutOfRange);
  EXPECT_EQ(read.taken, GetParam().taken);
}

// Above the greatest float, below the least, which rounds to 0, and an exponent
// beyond any type.
INSTANTIATE_TEST_SUITE_P(
    BeyondAFloat, FromCharsFloatOutOfRangeTest,
    ::testing::Values(FloatOutOfRangeCase{"AboveTheGreatest", "1e39,7", 4u},
                      FloatOutOfRangeCase{"BelowTheLeast", "-1.5e-46x", 8u},
                      FloatOutOfRangeCase{"HugeExponent", "1e99999999999",
                                          13u}),
    CaseName{});

/*!
 * Test that from_chars() of a float ends an invalid argument at the first
 * char, where no number begins, as the standard does.
 */
TEST_P(FromCharsFloatInvalidArgumentTest, EndsAtTheFirstChar) {
  Read<float> const read{ReadFloat(GetParam().text)};

  EXPECT_EQ(read.status, CharconvError::kInvalidArgument);
  EXPECT_EQ(read.taken, 0u);
}

// A letter, a sign alone, a point alone, and a sign, a point and an exponent
// without a digit.
INSTANTIATE_TEST_SUITE_P(NoNumber, FromCharsFloatInvalidArgumentTest,
                         ::testing::Values(TextCase{"Letter", "x"},
                                           TextCase{"MinusAlone", "-"},
                                           TextCase{"PointAlone", "."},
                                           TextCase{"NoDigit", "-.e1"}),
                         CaseName{});

/*!
 * Test that at the small end the least normal float, a subnormal one and the
 * least of those are read as the standard reads them, and that what rounds to 0
 * is out of range, as the standard has it, and leaves the value.
 */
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

/*!
 * Test that a 0 is read whatever its exponent, even one that would take any
 * other number out of range, that minus zero keeps its sign, and that a 0 of
 * 10000 digits is read.
 */
TEST(FromCharsFloatTest, ZeroWhateverItsExponent) {
  Read<float> const zero{ReadFloat("0e999999999")};
  EXPECT_TRUE(zero.status.IsOk());
  EXPECT_EQ(zero.value, 0.0F);
  Read<float> const negative{ReadFloat("-0.000")};
  EXPECT_EQ(negative.value, 0.0F);
  EXPECT_TRUE(std::signbit(negative.value));
  EXPECT_EQ(ReadFloat("0." + std::string(10000, '0')).value, 0.0F);
}

/*!
 * Test that thousands of zeros before or behind a 1, which its exponent
 * cancels, are read, and pi to 50 digits, far more than a float holds.
 */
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

/*!
 * Test that a dropped digit that is not 0 still rounds: 16777217 lies halfway
 * between two floats, and what follows it decides.
 */
TEST(FromCharsFloatTest, DigitsBehindTheTwentiethRound) {
  std::string const above{"16777217.0000000000000000001"};
  EXPECT_EQ(ReadFloat(above).value, Standard(above));
  EXPECT_EQ(ReadFloat(above).value, 16777218.0F);
  EXPECT_EQ(ReadFloat("16777217.0000000000000000000").value, 16777216.0F);
}

/*!
 * Test that 4999 digits between the point and the first significant one are
 * read, on either side of it, and that one more is out of range, whatever the
 * exponent.
 */
TEST(FromCharsFloatTest, TheDigitsBetweenThePointAndTheFirstOne) {
  std::string const zeros(4999, '0');
  EXPECT_EQ(ReadFloat("0." + zeros + "1e5000").value, 1.0F);
  std::string const beyond{"0." + zeros + "01e5001,7"};
  Read<float> const read_beyond{ReadFloat(beyond)};
  EXPECT_EQ(read_beyond.status, CharconvError::kOutOfRange);
  EXPECT_EQ(read_beyond.taken, beyond.size() - 2u);  // Behind its exponent
  EXPECT_EQ(ReadFloat("1" + zeros + "e-4999").value, 1.0F);
  EXPECT_EQ(ReadFloat("1" + zeros + "0e-5000").status,
            CharconvError::kOutOfRange);
  // Counted from the first digit, not from the twentieth, where it has more.
  std::string const twenty{"0." + std::string(4985, '0') +
                           "12345678901234567890e4990"};
  EXPECT_EQ(ReadFloat(twenty).value, Standard(twenty));
}

/*!
 * Test that 64 floats of every exponent, normal and subnormal, printed and read
 * back, are read as the standard reads them.
 *
 * - with the nine digits that tell any two floats apart
 * - with fewer digits, and with more, where the text lies between floats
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

/*!
 * Test that every value of each integer type of 8 and 16 bits, signed and
 * unsigned, is written and read back in the base.
 */
TEST_P(CharconvRoundTripTest, RoundTripsEveryValue) {
  RoundTripEveryValue<int8_t>(GetParam().base);
  RoundTripEveryValue<uint8_t>(GetParam().base);
  RoundTripEveryValue<int16_t>(GetParam().base);
  RoundTripEveryValue<uint16_t>(GetParam().base);
}

// The least base, the greatest, and the two a sketch shows.
INSTANTIATE_TEST_SUITE_P(Bases, CharconvRoundTripTest,
                         ::testing::Values(BaseCase{"Binary", 2},
                                           BaseCase{"Decimal", 10},
                                           BaseCase{"Hexadecimal", 16},
                                           BaseCase{"Base36", 36}),
                         CaseName{});

}  // namespace
}  // namespace utl_test
