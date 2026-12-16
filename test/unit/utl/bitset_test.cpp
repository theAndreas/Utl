// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// bitset: a row of N bits, kept in bytes.

#include <gtest/gtest.h>
#include <utl/bitset.h>
#include <utl/index_error.h>

#include <cstdint>
#include <type_traits>

#include "test/support/fixtures/unit/utl/bitset_fixture.h"

namespace utl_test {
namespace {

/*!
 * Test that a bitset takes a byte for each eight bits begun, one for a single
 * bit and for eight, two for nine, and needs no alignment.
 */
TEST(BitsetTest, TakesAByteForEachEightBits) {
  static_assert(sizeof(bitset<1>) == 1);
  static_assert(sizeof(bitset<8>) == 1);
  static_assert(sizeof(bitset<9>) == 2);
  static_assert(sizeof(bitset<40>) == 5);
  static_assert(alignof(bitset<40>) == 1);
}

/*!
 * Test that a bitset is stored and compared byte by byte, as a struct of
 * settings that holds it is.
 */
TEST(BitsetTest, IsCopiedAsItsBytes) {
  static_assert(std::is_trivially_copyable_v<bitset<40>>);
  static_assert(std::is_standard_layout_v<bitset<40>>);
}

/*!
 * Test that an integer passed where a bitset is expected does not become one
 * unasked, as the explicit constructor refuses the conversion.
 */
TEST(BitsetTest, IsNeverMadeFromAnIntegerByAccident) {
  static_assert(!std::is_convertible_v<uint64_t, bitset<8>>);
}

/*!
 * Test that what does not write is computed by the compiler, a constant of
 * every bit but bit 0 among it, as a default of settings needs one.
 */
TEST(BitsetTest, ComputesAtCompileTimeWhatDoesNotWrite) {
  constexpr bitset<8> kEmpty{};
  constexpr bitset<12> kFive{0x05};
  constexpr bitset<40> kAllButFirst{~bitset<40>{1}};

  static_assert(kEmpty.size() == 8);
  static_assert(!kEmpty[0] && !kEmpty[7]);
  static_assert(kFive[0] && !kFive[1] && kFive[2]);
  static_assert(!kAllButFirst[0] && kAllButFirst[1] && kAllButFirst[39]);
}

/*!
 * Test that a bitset made without a value does not leave its bytes as they lay
 * in memory.
 */
TEST(BitsetTest, StartsWithEveryBitCleared) {
  bitset<16> const bits;

  EXPECT_TRUE(bits.none());
  EXPECT_EQ(bits.count(), 0u);
}

/*!
 * Test that the bits of an integer of two bytes are kept at their positions,
 * bit 0 of the integer at position 0 and its high byte in the second byte.
 */
TEST(BitsetTest, KeepsTheBitsOfTheIntegerItIsMadeWith) {
  bitset<16> const bits{0xA501};

  EXPECT_TRUE(bits[0]);
  EXPECT_FALSE(bits[1]);
  EXPECT_TRUE(bits[8]);
  EXPECT_FALSE(bits[9]);
  EXPECT_TRUE(bits[10]);
  EXPECT_TRUE(bits[15]);
  EXPECT_EQ(bits.count(), 5u);
}

/*!
 * Test that a position past 64, which an integer does not reach, is cleared,
 * and bit 63 of the integer is kept, the integer known only when the test runs,
 * as the compiler would make a constant one.
 */
TEST(BitsetTest, ClearsThePositionsTheIntegerDoesNotReach) {
  uint64_t const volatile every{UINT64_MAX};

  bitset<72> const bits{every};

  EXPECT_TRUE(bits[63]);
  EXPECT_FALSE(bits[64]);
  EXPECT_EQ(bits.count(), 64u);
}

/*!
 * Test that an integer's bits beyond N are dropped, not kept in the last byte,
 * where all() and == would see them.
 */
TEST(BitsetTest, DropsTheBitsOfTheIntegerBeyondN) {
  bitset<4> const bits{0xFF};

  EXPECT_EQ(bits.count(), 4u);
  EXPECT_EQ(bits, ~bitset<4>{});
}

/*!
 * Test that size() is N, 9, not the 16 bits its two bytes have room for.
 */
TEST(BitsetTest, ReturnsItsSize) {
  bitset<9> const bits;

  EXPECT_EQ(bits.size(), 9u);
}

/*!
 * Test that a bit of the second byte is set and cleared through operator[],
 * and the others stay as they were.
 *
 * - Set position 9: it reads as set, and is the only one.
 * - Clear it again: none is set.
 */
TEST(BitsetTest, WritesABitByItsPosition) {
  bitset<12> bits;

  bits[9] = true;
  EXPECT_TRUE(bits[9]);
  EXPECT_EQ(bits.count(), 1u);

  bits[9] = false;
  EXPECT_TRUE(bits.none());
}

/*!
 * Test that the bit operator[] gives for writing reads as a bool, as the const
 * operator[] does.
 */
TEST(BitsetTest, ReadsABitByItsPositionForWriting) {
  bitset<12> bits{0x200};

  bool const set{bits[9]};
  bool const cleared{bits[8]};

  EXPECT_TRUE(set);
  EXPECT_FALSE(cleared);
}

/*!
 * Test that assigning one bit to another copies what the first reads, across
 * the bytes.
 */
TEST(BitsetTest, CopiesABitIntoAnother) {
  bitset<12> bits{0x200};

  bits[1] = bits[9];

  EXPECT_EQ(bits, bitset<12>{0x202});
}

/*!
 * Test that a bit of a temporary bitset is read as a copy.
 */
TEST(BitsetTest, ReadsABitOfATemporary) {
  EXPECT_TRUE(bitset<12>{0x400}[10]);
  EXPECT_FALSE(bitset<12>{0x400}[11]);
}

/*!
 * Test that test() gives the bit at the last position, which lies within, set
 * and cleared.
 */
TEST(BitsetTest, ReadsAPositionWithinNChecked) {
  bitset<9> const bits{0x100};

  EXPECT_TRUE(bits.test(8).ValueOr(false));
  EXPECT_FALSE(bits.test(7).ValueOr(true));
}

/*!
 * Test that test() refuses the position N, which lies in the last byte but
 * beyond the bits, and one far beyond the bytes.
 */
TEST(BitsetTest, RefusesACheckedPositionBeyondN) {
  bitset<9> const bits;

  EXPECT_EQ(bits.test(9).status(), utl::IndexError::kOutOfRange);
  EXPECT_EQ(bits.test(100).status(), utl::IndexError::kOutOfRange);
}

/*!
 * Test that set() of a position sets that bit, and returns the bitset it
 * changed.
 */
TEST(BitsetTest, SetsABitByItsPosition) {
  bitset<12> bits;

  bitset<12> const& changed{bits.set(10)};

  EXPECT_EQ(&changed, &bits);
  EXPECT_EQ(bits, bitset<12>{0x400});
}

/*!
 * Test that set() of a position with false clears that bit alone.
 */
TEST(BitsetTest, SetsABitToAValue) {
  bitset<12> bits{0x401};

  bits.set(10, false);

  EXPECT_EQ(bits, bitset<12>{0x001});
}

/*!
 * Test that reset() of a position clears that bit alone, and returns the
 * bitset it changed.
 */
TEST(BitsetTest, ClearsABitByItsPosition) {
  bitset<12> bits{0x401};

  bitset<12> const& changed{bits.reset(0)};

  EXPECT_EQ(&changed, &bits);
  EXPECT_EQ(bits, bitset<12>{0x400});
}

/*!
 * Test that set() sets every bit of N, 12, and none of the four beyond it in
 * the last byte, which count() would see.
 */
TEST(BitsetTest, SetsEveryBit) {
  bitset<12> bits;

  bitset<12> const& changed{bits.set()};

  EXPECT_EQ(&changed, &bits);
  EXPECT_EQ(bits.count(), 12u);
  EXPECT_TRUE(bits.all());
}

/*!
 * Test that set() of a bitset whose N fills its last byte sets all of it.
 */
TEST(BitsetTest, SetsEveryBitOfWholeBytes) {
  bitset<16> bits;

  bits.set();

  EXPECT_EQ(bits, bitset<16>{0xFFFF});
}

/*!
 * Test that reset() clears every bit, of both bytes, and returns the bitset it
 * changed.
 */
TEST(BitsetTest, ClearsEveryBit) {
  bitset<12> bits{0xFFF};

  bitset<12> const& changed{bits.reset()};

  EXPECT_EQ(&changed, &bits);
  EXPECT_TRUE(bits.none());
}

/*!
 * Test that count() counts the bits set in every byte, and at both ends.
 */
TEST(BitsetTest, CountsTheBitsThatAreSet) {
  bitset<24> const bits{0x810F01};

  EXPECT_EQ(bits.count(), 7u);
}

/*!
 * Test that all() is false where the last bit alone is cleared, and true where
 * it is set too.
 */
TEST(BitsetTest, TellsWhetherEveryBitIsSet) {
  bitset<9> const all_but_last{0x0FF};
  bitset<9> const every{0x1FF};

  EXPECT_FALSE(all_but_last.all());
  EXPECT_TRUE(every.all());
}

/*!
 * Test that any() and none() see a bit set in the last byte alone.
 */
TEST(BitsetTest, TellsWhetherABitIsSet) {
  bitset<9> const empty;
  bitset<9> const last{0x100};

  EXPECT_FALSE(empty.any());
  EXPECT_TRUE(empty.none());
  EXPECT_TRUE(last.any());
  EXPECT_FALSE(last.none());
}

/*!
 * Test that operator~ turns every bit of N and none beyond it, so that the
 * copy counts the bits the original lacks.
 */
TEST(BitsetTest, TurnsEveryBit) {
  bitset<12> const bits{0x801};

  bitset<12> const turned{~bits};

  EXPECT_EQ(turned, bitset<12>{0x7FE});
  EXPECT_EQ(turned.count(), 10u);
}

/*!
 * Test that two bitsets differ in a bit of the last byte, and equal each other
 * once it is the same.
 */
TEST(BitsetTest, ComparesBitByBit) {
  bitset<12> const bits{0x801};
  bitset<12> other{0x001};

  EXPECT_NE(bits, other);
  other[11] = true;
  EXPECT_EQ(bits, other);
}

}  // namespace
}  // namespace utl_test
