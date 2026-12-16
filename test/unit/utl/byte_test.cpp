// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// byte: a byte of raw data, as std::byte of C++17, with to_integer() and the
// bitwise operators.

#include <gtest/gtest.h>
#include <utl/byte.h>

#include <cstdint>
#include <type_traits>

#include "test/support/fixtures/unit/utl/byte_fixture.h"

namespace utl_test {
namespace {

/*!
 * Test that a byte is the type std::byte is: an enum, so that it is no number,
 * of one unsigned char, so that it may alias any object, and copied as one.
 */
TEST(ByteTest, IsAnEnumOfUnsignedCharInOneByte) {
  static_assert(sizeof(utl::byte) == 1);
  static_assert(std::is_enum_v<utl::byte>);
  static_assert(
      std::is_same_v<std::underlying_type_t<utl::byte>, unsigned char>);
  static_assert(std::is_trivially_copyable_v<utl::byte>);
}

/*!
 * Test that a byte converts neither from an int nor to one, and that it has
 * no +, as it is no number.
 *
 * - two unsigned chars, its underlying type, add, so HasPlus can be true
 * - two bytes, and a byte and an int, do not
 */
TEST(ByteTest, IsNoNumberWithoutACast) {
  static_assert(!std::is_convertible_v<int, utl::byte>);
  static_assert(!std::is_convertible_v<utl::byte, int>);
  static_assert(HasPlus<unsigned char, unsigned char>::value);
  static_assert(!HasPlus<utl::byte, utl::byte>::value);
  static_assert(!HasPlus<utl::byte, int>::value);
}

/*!
 * Test that to_integer() and each operator that has no side effect are computed
 * where the compiler computes them, as a constant needs it.
 */
TEST(ByteTest, ComputesAtCompileTimeWhatHasNoSideEffect) {
  static_assert(utl::to_integer<uint8_t>(static_cast<utl::byte>(0xA5)) == 0xA5);
  static_assert((static_cast<utl::byte>(0x0F) | static_cast<utl::byte>(0xF0)) ==
                static_cast<utl::byte>(0xFF));
  static_assert((static_cast<utl::byte>(0x01) << 7) ==
                static_cast<utl::byte>(0x80));
  static_assert((static_cast<utl::byte>(0x0C) & static_cast<utl::byte>(0x0A)) ==
                static_cast<utl::byte>(0x08));
  static_assert((static_cast<utl::byte>(0x0C) ^ static_cast<utl::byte>(0x0A)) ==
                static_cast<utl::byte>(0x06));
  static_assert(~static_cast<utl::byte>(0x0F) == static_cast<utl::byte>(0xF0));
  static_assert((static_cast<utl::byte>(0x80) >> 7) ==
                static_cast<utl::byte>(0x01));
}

/*!
 * Test that to_integer() gives a type wider than a byte when asked for it, and
 * that ~ and a shift give a byte, not the int of a promotion.
 */
TEST(ByteTest, GivesTheTypeAskedForAndAByteOfEachOperator) {
  static_assert(std::is_same_v<decltype(utl::to_integer<uint16_t>(utl::byte{})),
                               uint16_t>);
  static_assert(std::is_same_v<decltype(~utl::byte{}), utl::byte>);
  static_assert(std::is_same_v<decltype(utl::byte{} >> 1), utl::byte>);
}

/*!
 * Test that a byte made with empty braces, as a buffer is cleared, is 0, as an
 * enum so made is.
 */
TEST(ByteTest, IsZeroWhenValueInitialized) {
  utl::byte const value{};

  EXPECT_EQ(utl::to_integer<int>(value), 0);
}

/*!
 * Test that a byte above 0x7F is read as an unsigned of its width, an int and a
 * wider unsigned, none of which sees it negative.
 */
TEST(ByteTest, ToIntegerGivesTheBitsAsTheTypeAskedFor) {
  auto const value{static_cast<utl::byte>(0xA5)};

  EXPECT_EQ(utl::to_integer<uint8_t>(value), 0xA5);
  EXPECT_EQ(utl::to_integer<int>(value), 165);
  EXPECT_EQ(utl::to_integer<uint32_t>(value), 165u);
}

/*!
 * Test that an int8_t reads the largest byte it can as positive, and the two
 * from 0x80 on as negative.
 */
TEST(ByteTest, ToIntegerOfASignedCharIsNegativeFrom0x80) {
  EXPECT_EQ(utl::to_integer<int8_t>(static_cast<utl::byte>(0x7F)), 127);
  EXPECT_EQ(utl::to_integer<int8_t>(static_cast<utl::byte>(0x80)), -128);
  EXPECT_EQ(utl::to_integer<int8_t>(static_cast<utl::byte>(0xFF)), -1);
}

/*!
 * Test that a bool reads a byte of only its top bit as true, rather than
 * cutting the bit off, and a byte of 0 as false.
 */
TEST(ByteTest, ToIntegerTakesABool) {
  EXPECT_TRUE(utl::to_integer<bool>(static_cast<utl::byte>(0x80)));
  EXPECT_FALSE(utl::to_integer<bool>(utl::byte{}));
}

/*!
 * Test that the or of two bytes without a bit in common has all their bits.
 */
TEST(ByteTest, OrSetsTheBitsOfEither) {
  auto const value{static_cast<utl::byte>(0x0C) | static_cast<utl::byte>(0x03)};

  EXPECT_EQ(value, static_cast<utl::byte>(0x0F));
}

/*!
 * Test that the and of two bytes of two bits each, which share one, keeps that
 * one.
 */
TEST(ByteTest, AndKeepsTheBitsOfBoth) {
  auto const value{static_cast<utl::byte>(0x0C) & static_cast<utl::byte>(0x0A)};

  EXPECT_EQ(value, static_cast<utl::byte>(0x08));
}

/*!
 * Test that the xor of the same two bytes as the and takes drops their shared
 * bit.
 */
TEST(ByteTest, XorKeepsTheBitsOfOneOnly) {
  auto const value{static_cast<utl::byte>(0x0C) ^ static_cast<utl::byte>(0x0A)};

  EXPECT_EQ(value, static_cast<utl::byte>(0x06));
}

/*!
 * Test that the result read as an int has no bit above the eighth, which it
 * would have if ~ were left in the int of the promotion.
 */
TEST(ByteTest, NotFlipsTheEightBitsAndNoMore) {
  auto const value{~static_cast<utl::byte>(0x0F)};

  EXPECT_EQ(utl::to_integer<int>(value), 0xF0);
}

/*!
 * Test that the top bit shifted out is dropped, which the unsigned int the
 * shift is done in would keep.
 */
TEST(ByteTest, ShiftLeftDropsWhatLeavesTheByte) {
  auto const value{static_cast<utl::byte>(0x81) << 1};

  EXPECT_EQ(value, static_cast<utl::byte>(0x02));
}

/*!
 * Test that the top bit shifted to the bottom leaves zeros behind, where a
 * signed char would have filled with ones.
 */
TEST(ByteTest, ShiftRightFillsWithZeros) {
  auto const value{static_cast<utl::byte>(0x80) >> 7};

  EXPECT_EQ(value, static_cast<utl::byte>(0x01));
}

/*!
 * Test that a shift takes a count of the narrowest type and one of unsigned
 * long, as a sketch has either at hand.
 */
TEST(ByteTest, ShiftTakesACountOfAnyIntegerType) {
  uint8_t const count{4};

  EXPECT_EQ(static_cast<utl::byte>(0x0F) << count,
            static_cast<utl::byte>(0xF0));
  EXPECT_EQ(static_cast<utl::byte>(0xF0) >> 4uL, static_cast<utl::byte>(0x0F));
}

/*!
 * Test that a count of 0, the edge, keeps the byte, both ways.
 */
TEST(ByteTest, ShiftByZeroKeepsTheByte) {
  EXPECT_EQ(static_cast<utl::byte>(0xA5) << 0, static_cast<utl::byte>(0xA5));
  EXPECT_EQ(static_cast<utl::byte>(0xA5) >> 0, static_cast<utl::byte>(0xA5));
}

/*!
 * Test that a bool as the count, which counts as an integer type, shifts by 1
 * for true and by 0 for false.
 */
TEST(ByteTest, ShiftTakesABoolCount) {
  EXPECT_EQ(static_cast<utl::byte>(0x01) << true, static_cast<utl::byte>(0x02));
  EXPECT_EQ(static_cast<utl::byte>(0x02) >> false,
            static_cast<utl::byte>(0x02));
}

/*!
 * Test that a count of 8, defined as the shift is done in an unsigned int,
 * moves every bit out.
 */
TEST(ByteTest, ShiftByTheWholeByteGivesZero) {
  EXPECT_EQ(static_cast<utl::byte>(0xFF) << 8, utl::byte{});
  EXPECT_EQ(static_cast<utl::byte>(0xFF) >> 8, utl::byte{});
}

/*!
 * Test that a bit is added to the left byte, and that the reference returned is
 * of the left byte, not of a copy.
 */
TEST(ByteTest, OrAssignChangesTheLeftAndReturnsIt) {
  auto value{static_cast<utl::byte>(0x01)};

  utl::byte const& result{value |= static_cast<utl::byte>(0x10)};

  EXPECT_EQ(value, static_cast<utl::byte>(0x11));
  EXPECT_EQ(&result, &value);
}

/*!
 * Test that a bit is taken from the left byte, and that the reference returned
 * is to it.
 */
TEST(ByteTest, AndAssignChangesTheLeftAndReturnsIt) {
  auto value{static_cast<utl::byte>(0x11)};

  utl::byte const& result{value &= static_cast<utl::byte>(0x10)};

  EXPECT_EQ(value, static_cast<utl::byte>(0x10));
  EXPECT_EQ(&result, &value);
}

/*!
 * Test that a bit is flipped off in the left byte, and that the reference
 * returned is to it.
 */
TEST(ByteTest, XorAssignChangesTheLeftAndReturnsIt) {
  auto value{static_cast<utl::byte>(0x11)};

  utl::byte const& result{value ^= static_cast<utl::byte>(0x01)};

  EXPECT_EQ(value, static_cast<utl::byte>(0x10));
  EXPECT_EQ(&result, &value);
}

/*!
 * Test that the top bit is shifted out of the left byte, and that the reference
 * returned is to it.
 */
TEST(ByteTest, ShiftLeftAssignChangesTheLeftAndReturnsIt) {
  auto value{static_cast<utl::byte>(0x81)};

  utl::byte const& result{value <<= 1};

  EXPECT_EQ(value, static_cast<utl::byte>(0x02));
  EXPECT_EQ(&result, &value);
}

/*!
 * Test that the bottom bit is shifted out of the left byte, and that the
 * reference returned is to it.
 */
TEST(ByteTest, ShiftRightAssignChangesTheLeftAndReturnsIt) {
  auto value{static_cast<utl::byte>(0x81)};

  utl::byte const& result{value >>= 1};

  EXPECT_EQ(value, static_cast<utl::byte>(0x40));
  EXPECT_EQ(&result, &value);
}

}  // namespace
}  // namespace utl_test
