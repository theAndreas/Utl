// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// byte: a byte of raw data, as std::byte of C++17, with to_integer() and the
// bitwise operators.

#include <gtest/gtest.h>
#include <utl/byte.h>

#include <cstdint>
#include <type_traits>

namespace utl_test {
namespace {

// Whether a + b compiles for an A and a B: a byte is no number.
template <typename A, typename B, typename = void>
struct HasPlus : std::false_type {};
template <typename A, typename B>
struct HasPlus<A, B,
               std::void_t<decltype(std::declval<A>() + std::declval<B>())>>
    : std::true_type {};

// One byte, an enum of unsigned char.
static_assert(sizeof(utl::byte) == 1);
static_assert(std::is_enum_v<utl::byte>);
static_assert(std::is_same_v<std::underlying_type_t<utl::byte>, unsigned char>);
static_assert(std::is_trivially_copyable_v<utl::byte>);

// Neither made of a number nor one without a cast, and no arithmetic.
static_assert(!std::is_convertible_v<int, utl::byte>);
static_assert(!std::is_convertible_v<utl::byte, int>);
static_assert(!HasPlus<utl::byte, utl::byte>::value);
static_assert(!HasPlus<utl::byte, int>::value);

// The compiler computes what has no side effect.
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

// The type to_integer() is asked for, and a byte of every operator.
static_assert(
    std::is_same_v<decltype(utl::to_integer<uint16_t>(utl::byte{})), uint16_t>);
static_assert(std::is_same_v<decltype(~utl::byte{}), utl::byte>);
static_assert(std::is_same_v<decltype(utl::byte{} >> 1), utl::byte>);

TEST(ByteTest, IsZeroWhenValueInitialized) {
  utl::byte const value{};

  EXPECT_EQ(utl::to_integer<int>(value), 0);
}

TEST(ByteTest, ToIntegerGivesTheBitsAsTheTypeAskedFor) {
  auto const value{static_cast<utl::byte>(0xA5)};

  EXPECT_EQ(utl::to_integer<uint8_t>(value), 0xA5);
  EXPECT_EQ(utl::to_integer<int>(value), 165);
  EXPECT_EQ(utl::to_integer<uint32_t>(value), 165u);
}

TEST(ByteTest, ToIntegerOfASignedCharIsNegativeFrom0x80) {
  EXPECT_EQ(utl::to_integer<int8_t>(static_cast<utl::byte>(0x7F)), 127);
  EXPECT_EQ(utl::to_integer<int8_t>(static_cast<utl::byte>(0x80)), -128);
  EXPECT_EQ(utl::to_integer<int8_t>(static_cast<utl::byte>(0xFF)), -1);
}

TEST(ByteTest, ToIntegerTakesABool) {
  EXPECT_TRUE(utl::to_integer<bool>(static_cast<utl::byte>(0x80)));
  EXPECT_FALSE(utl::to_integer<bool>(utl::byte{}));
}

TEST(ByteTest, OrSetsTheBitsOfEither) {
  auto const value{static_cast<utl::byte>(0x0C) | static_cast<utl::byte>(0x03)};

  EXPECT_EQ(value, static_cast<utl::byte>(0x0F));
}

TEST(ByteTest, AndKeepsTheBitsOfBoth) {
  auto const value{static_cast<utl::byte>(0x0C) & static_cast<utl::byte>(0x0A)};

  EXPECT_EQ(value, static_cast<utl::byte>(0x08));
}

TEST(ByteTest, XorKeepsTheBitsOfOneOnly) {
  auto const value{static_cast<utl::byte>(0x0C) ^ static_cast<utl::byte>(0x0A)};

  EXPECT_EQ(value, static_cast<utl::byte>(0x06));
}

TEST(ByteTest, NotFlipsTheEightBitsAndNoMore) {
  auto const value{~static_cast<utl::byte>(0x0F)};

  EXPECT_EQ(utl::to_integer<int>(value), 0xF0);
}

TEST(ByteTest, ShiftLeftDropsWhatLeavesTheByte) {
  auto const value{static_cast<utl::byte>(0x81) << 1};

  EXPECT_EQ(value, static_cast<utl::byte>(0x02));
}

TEST(ByteTest, ShiftRightFillsWithZeros) {
  auto const value{static_cast<utl::byte>(0x80) >> 7};

  EXPECT_EQ(value, static_cast<utl::byte>(0x01));
}

TEST(ByteTest, ShiftTakesACountOfAnyIntegerType) {
  uint8_t const count{4};

  EXPECT_EQ(static_cast<utl::byte>(0x0F) << count,
            static_cast<utl::byte>(0xF0));
  EXPECT_EQ(static_cast<utl::byte>(0xF0) >> 4uL, static_cast<utl::byte>(0x0F));
}

TEST(ByteTest, ShiftByZeroKeepsTheByte) {
  EXPECT_EQ(static_cast<utl::byte>(0xA5) << 0, static_cast<utl::byte>(0xA5));
  EXPECT_EQ(static_cast<utl::byte>(0xA5) >> 0, static_cast<utl::byte>(0xA5));
}

TEST(ByteTest, ShiftTakesABoolCount) {
  EXPECT_EQ(static_cast<utl::byte>(0x01) << true, static_cast<utl::byte>(0x02));
  EXPECT_EQ(static_cast<utl::byte>(0x02) >> false,
            static_cast<utl::byte>(0x02));
}

TEST(ByteTest, ShiftByTheWholeByteGivesZero) {
  EXPECT_EQ(static_cast<utl::byte>(0xFF) << 8, utl::byte{});
  EXPECT_EQ(static_cast<utl::byte>(0xFF) >> 8, utl::byte{});
}

TEST(ByteTest, OrAssignChangesTheLeftAndReturnsIt) {
  auto value{static_cast<utl::byte>(0x01)};

  utl::byte const& result{value |= static_cast<utl::byte>(0x10)};

  EXPECT_EQ(value, static_cast<utl::byte>(0x11));
  EXPECT_EQ(&result, &value);
}

TEST(ByteTest, AndAssignChangesTheLeftAndReturnsIt) {
  auto value{static_cast<utl::byte>(0x11)};

  utl::byte const& result{value &= static_cast<utl::byte>(0x10)};

  EXPECT_EQ(value, static_cast<utl::byte>(0x10));
  EXPECT_EQ(&result, &value);
}

TEST(ByteTest, XorAssignChangesTheLeftAndReturnsIt) {
  auto value{static_cast<utl::byte>(0x11)};

  utl::byte const& result{value ^= static_cast<utl::byte>(0x01)};

  EXPECT_EQ(value, static_cast<utl::byte>(0x10));
  EXPECT_EQ(&result, &value);
}

TEST(ByteTest, ShiftLeftAssignChangesTheLeftAndReturnsIt) {
  auto value{static_cast<utl::byte>(0x81)};

  utl::byte const& result{value <<= 1};

  EXPECT_EQ(value, static_cast<utl::byte>(0x02));
  EXPECT_EQ(&result, &value);
}

TEST(ByteTest, ShiftRightAssignChangesTheLeftAndReturnsIt) {
  auto value{static_cast<utl::byte>(0x81)};

  utl::byte const& result{value >>= 1};

  EXPECT_EQ(value, static_cast<utl::byte>(0x40));
  EXPECT_EQ(&result, &value);
}

}  // namespace
}  // namespace utl_test
