// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Bit: single bits and groups of bits of an unsigned integer.

#include <gtest/gtest.h>
#include <stdint.h>
#include <utl/bit.h>

#include <type_traits>

namespace utl_test {
namespace {

using utl::Bit;

// Tests the narrowest and a wide integer: a Bit adds no byte to the integer it
// holds, and is copied as the integer is.
TEST(BitTest, IsAsLargeAsItsIntegerAndCopiedAsOne) {
  static_assert(sizeof(Bit<uint8_t>) == 1);
  static_assert(sizeof(Bit<uint32_t>) == 4);
  static_assert(std::is_trivially_copyable_v<Bit<uint8_t>>);
}

// Tests the conversion the explicit constructor refuses: an integer passed
// where a Bit is expected does not become one unasked.
TEST(BitTest, IsNeverMadeFromItsIntegerByAccident) {
  static_assert(!std::is_convertible_v<uint8_t, Bit<uint8_t>>);
}

// Tests every function that does not write where the compiler computes it, as
// a constant of a register or a table needs it.
TEST(BitTest, ComputesAtCompileTimeWhatDoesNotWrite) {
  constexpr Bit<uint8_t> kEmpty{};
  constexpr Bit<uint8_t> kFive{0x05};
  static_assert(kEmpty.value() == 0x00);
  static_assert(kFive.value() == 0x05);
  static_assert(kFive[0] && !kFive[1] && kFive[2]);
  static_assert(Bit<uint8_t>::ToMask(7) == 0x80);
  static_assert(Bit<uint8_t>::Combine(0x01, 0x80) == 0x81);
  static_assert(Bit<uint8_t>::SetBit(0x01, 7) == 0x81);
  static_assert(Bit<uint8_t>::ClearBit(0x81, 7) == 0x01);
  static_assert(Bit<uint8_t>::ToggleBit(0x01, 0) == 0x00);
  static_assert(Bit<uint8_t>::WriteBit(0x00, 3, true) == 0x08);
  static_assert(Bit<uint8_t>::ReadBit(0x08, 3));
  static_assert(Bit<uint8_t>::ReadBitGroup(0x3C, 0x0F) == 0x0C);
  static_assert(Bit<uint8_t>::ReadBitGroup(0x3C, 0x03, 4) == 0x03);
  static_assert(Bit<uint8_t>::ToggleBitGroup(0x3C, 0x0F) == 0x33);
  static_assert(Bit<uint8_t>::ShiftUp(0x03, 2) == 0x0C);
  static_assert(Bit<uint8_t>::ShiftDown(0x0C, 2) == 0x03);
}

// Tests a Bit made without a value, whose integer is not left as it lay in
// memory.
TEST(BitTest, StartsWithEveryBitCleared) {
  Bit<uint16_t> const bits;

  EXPECT_EQ(bits.value(), 0x0000);
}

// Tests a pattern with bits set in both bytes of 16 bits, so that neither
// byte is lost.
TEST(BitTest, KeepsTheValueItIsMadeWith) {
  Bit<uint16_t> const bits{0xA5A5};

  EXPECT_EQ(bits.value(), 0xA5A5);
}

// Tests a Bit of every bit set first, so that the bits the new value clears
// show it replaced, not or'ed in.
TEST(BitTest, ReplacesEveryBitBySetValue) {
  Bit<uint8_t> bits{0xFF};

  bits.set_value(0x12);

  EXPECT_EQ(bits.value(), 0x12);
}

// Tests a const Bit, which reads without a Reference, at both ends and at two
// cleared bits between.
TEST(BitTest, ReadsABitByIndex) {
  Bit<uint8_t> const bits{0x81};

  EXPECT_TRUE(bits[0]);
  EXPECT_FALSE(bits[1]);
  EXPECT_FALSE(bits[6]);
  EXPECT_TRUE(bits[7]);
}

// Tests the Reference of a Bit that is not const, which reads as a bool as the
// const operator[] does.
TEST(BitTest, ReadsABitByIndexForWriting) {
  Bit<uint8_t> bits{0x80};

  bool const top{bits[7]};
  bool const bottom{bits[0]};

  EXPECT_TRUE(top);
  EXPECT_FALSE(bottom);
}

// Tests the highest bit set through a Reference, beside a set bit that stays.
TEST(BitTest, SetsABitByIndex) {
  Bit<uint8_t> bits{0x01};

  bits[7] = true;

  EXPECT_EQ(bits.value(), 0x81);
}

// Tests the highest bit cleared through a Reference, out of every bit set.
TEST(BitTest, ClearsABitByIndex) {
  Bit<uint8_t> bits{0xFF};

  bits[7] = false;

  EXPECT_EQ(bits.value(), 0x7F);
}

/*
 * Tests one Reference assigned to another, which copies the bit, as
 * std::bitset does, and does not rebind:
 * - bit 0 takes bit 1, a set one, and is set;
 * - bit 1 then takes bit 2, a cleared one, and is cleared.
 */
TEST(BitTest, CopiesABitByIndex) {
  Bit<uint8_t> bits{0x02};

  bits[0] = bits[1];
  bits[1] = bits[2];

  EXPECT_EQ(bits.value(), 0x01);
}

// Tests a Reference assigned to itself, by a name and by operator[] twice:
// it reads its bit and writes it back unchanged.
TEST(BitTest, KeepsABitAssignedToItself) {
  Bit<uint8_t> bits{0x08};
  Bit<uint8_t>::Reference third{bits[3]};
  Bit<uint8_t>::Reference const& same{third};

  third = same;
  bits[0] = bits[0];

  EXPECT_EQ(bits.value(), 0x08);
}

// Tests a bit copied from one Bit into another, where the source is only read.
TEST(BitTest, CopiesABitOfAnotherByIndex) {
  Bit<uint8_t> source{0x04};
  Bit<uint8_t> target{0x00};

  target[0] = source[2];

  EXPECT_EQ(target.value(), 0x01);
  EXPECT_EQ(source.value(), 0x04);
}

// Tests a Reference assigned from a temporary, which takes the move assignment
// and still copies the bit.
TEST(BitTest, MovesABitByIndex) {
  Bit<uint8_t> bits{0x08};

  bits[0] = Bit<uint8_t>::Reference{bits[3]};

  EXPECT_EQ(bits.value(), 0x09);
}

// Tests the Reference an assignment returns, written through by the next one.
TEST(BitTest, ChainsAWriteByIndex) {
  Bit<uint8_t> bits{0x00};

  bits[0] = bits[1] = true;

  EXPECT_EQ(bits.value(), 0x03);
}

// Tests a copy made by the constructor, not by assignment: it refers to the
// same bit, so that a write through it is read through the first.
TEST(BitTest, KeepsAReferenceToTheSameBitWhenCopied) {
  Bit<uint8_t> bits{0x00};
  Bit<uint8_t>::Reference const first{bits[4]};
  Bit<uint8_t>::Reference second{first};

  second = true;

  EXPECT_TRUE(first);
  EXPECT_EQ(bits.value(), 0x10);
}

// Tests position 0 in the narrowest integer and the widest.
TEST(BitTest, MakesTheMaskOfTheLowestBit) {
  EXPECT_EQ(Bit<uint8_t>::ToMask(0), 0x01);
  EXPECT_EQ(Bit<uint64_t>::ToMask(0), 0x01u);
}

// Tests the top position of each width, where a shift done in a narrower type
// than the integer would lose the bit.
TEST(BitTest, MakesTheMaskOfTheHighestBit) {
  EXPECT_EQ(Bit<uint8_t>::ToMask(7), 0x80);
  EXPECT_EQ(Bit<uint16_t>::ToMask(15), 0x8000);
  EXPECT_EQ(Bit<uint32_t>::ToMask(31), 0x80000000uL);
  EXPECT_EQ(Bit<uint64_t>::ToMask(63), 0x8000000000000000uLL);
}

// Tests two masks apart and two that overlap, whose shared bits count once.
TEST(BitTest, CombinesTwoMasks) {
  EXPECT_EQ(Bit<uint8_t>::Combine(0x01, 0x80), 0x81);
  EXPECT_EQ(Bit<uint8_t>::Combine(0x0F, 0x3C), 0x3F);
}

// Tests more masks than two, one in each nibble of 16 bits.
TEST(BitTest, CombinesFourMasks) {
  EXPECT_EQ(Bit<uint16_t>::Combine(0x0001, 0x0010, 0x0100, 0x8000), 0x8111);
}

// Tests the edge of two empty masks.
TEST(BitTest, CombinesNoBitToNone) {
  EXPECT_EQ(Bit<uint8_t>::Combine(0x00, 0x00), 0x00);
}

// Tests a cleared bit set, and a bit already set, which stays so.
TEST(BitTest, SetsABitAndLeavesTheOthers) {
  EXPECT_EQ(Bit<uint8_t>::SetBit(0x10, 0), 0x11);
  EXPECT_EQ(Bit<uint8_t>::SetBit(0x10, 4), 0x10);
}

// Tests the top bit cleared in 8 and in 16 bits, and once where it is clear
// already.
TEST(BitTest, ClearsABitAndLeavesTheOthers) {
  EXPECT_EQ(Bit<uint8_t>::ClearBit(0xFF, 7), 0x7F);
  EXPECT_EQ(Bit<uint8_t>::ClearBit(0x7F, 7), 0x7F);
  EXPECT_EQ(Bit<uint16_t>::ClearBit(0xFFFF, 15), 0x7FFF);
}

// Tests 8 bits, where ~ gives a negative int that is cut back to the byte, and
// 32 bits with both ends set.
TEST(BitTest, InvertsEveryBit) {
  static_assert(Bit<uint8_t>::Invert(0x0fu) == 0xf0u, "every bit turned");
  EXPECT_EQ(Bit<uint8_t>::Invert(0u), 0xffu);
  EXPECT_EQ(Bit<uint32_t>::Invert(0x80000001u), 0x7ffffffeu);
}

// Tests the same bit toggled up and back down.
TEST(BitTest, TogglesABit) {
  EXPECT_EQ(Bit<uint8_t>::ToggleBit(0x00, 7), 0x80);
  EXPECT_EQ(Bit<uint8_t>::ToggleBit(0x80, 7), 0x00);
}

// Tests a bit set in a cleared value and cleared in a set one, the others
// kept.
TEST(BitTest, WritesABit) {
  EXPECT_EQ(Bit<uint8_t>::WriteBit(0x00, 2, true), 0x04);
  EXPECT_EQ(Bit<uint8_t>::WriteBit(0xFF, 2, false), 0xFB);
}

// Tests the top bit of 32, set and cleared with every other bit the opposite,
// and the bottom bit.
TEST(BitTest, ReadsABit) {
  EXPECT_TRUE(Bit<uint32_t>::ReadBit(0x80000000uL, 31));
  EXPECT_FALSE(Bit<uint32_t>::ReadBit(0x7FFFFFFFuL, 31));
  EXPECT_TRUE(Bit<uint32_t>::ReadBit(0x00000001uL, 0));
}

// Tests two masks on one value, whose bits come back where they stand, not
// shifted.
TEST(BitTest, ReadsAGroupInPlace) {
  EXPECT_EQ(Bit<uint8_t>::ReadBitGroup(0xB6, 0x30), 0x30);
  EXPECT_EQ(Bit<uint8_t>::ReadBitGroup(0xB6, 0x0F), 0x06);
}

// Tests a field as a datasheet gives it, by its unshifted mask and the
// position of its lowest bit, and at position 0.
TEST(BitTest, ReadsAGroupShiftedDown) {
  EXPECT_EQ(Bit<uint8_t>::ReadBitGroup(0xB6, 0x03, 4), 0x03);
  EXPECT_EQ(Bit<uint8_t>::ReadBitGroup(0xB6, 0x07, 0), 0x06);
}

// Tests fields that end at the top bit, in 8 and in 16 bits, and one of a
// single bit.
TEST(BitTest, ReadsTheHighestGroupShiftedDown) {
  EXPECT_EQ(Bit<uint8_t>::ReadBitGroup(0xC0, 0x03, 6), 0x03);
  EXPECT_EQ(Bit<uint16_t>::ReadBitGroup(0xF000, 0x0F, 12), 0x0F);
  EXPECT_EQ(Bit<uint8_t>::ReadBitGroup(0x80, 0x01, 7), 0x01);
}

// Tests a mask over two set and two cleared bits, so that both kinds flip,
// beside set bits outside it.
TEST(BitTest, TogglesAGroupAndLeavesTheOthers) {
  EXPECT_EQ(Bit<uint8_t>::ToggleBitGroup(0x3C, 0x0F), 0x33);
}

// Tests a mask of every bit of a byte, where the xor is done in an int and has
// to be cut back to 8 bits.
TEST(BitTest, TogglesTheTopBitOfAByte) {
  EXPECT_EQ(Bit<uint8_t>::ToggleBitGroup(0x0F, 0xFF), 0xF0);
}

// Tests a full mask of 32 bits, as wide as an unsigned int, half of it set.
TEST(BitTest, TogglesEveryBitOfAFullMask) {
  EXPECT_EQ(Bit<uint32_t>::ToggleBitGroup(0x0000FFFFuL, 0xFFFFFFFFuL),
            0xFFFF0000uL);
}

// Tests the edge of an empty mask.
TEST(BitTest, TogglesNoBitOfAnEmptyMask) {
  EXPECT_EQ(Bit<uint16_t>::ToggleBitGroup(0xA5A5u, 0x0000u), 0xA5A5u);
}

// Tests a shift by one, and by zero, which keeps the value.
TEST(BitTest, ShiftsUp) {
  EXPECT_EQ(Bit<uint8_t>::ShiftUp(0x05, 1), 0x0A);
  EXPECT_EQ(Bit<uint8_t>::ShiftUp(0x05, 0), 0x05);
}

// Tests the top bit shifted out in 8 bits, where the shift is done in an int
// that would keep it, and in 16 bits.
TEST(BitTest, DropsTheBitsShiftedUpBeyondTheTop) {
  EXPECT_EQ(Bit<uint8_t>::ShiftUp(0x81, 1), 0x02);
  EXPECT_EQ(Bit<uint8_t>::ShiftUp(0x03, 7), 0x80);
  EXPECT_EQ(Bit<uint16_t>::ShiftUp(0x8001, 15), 0x8000);
}

// Tests a shift by one, and by zero, which keeps the value.
TEST(BitTest, ShiftsDown) {
  EXPECT_EQ(Bit<uint8_t>::ShiftDown(0x0A, 1), 0x05);
  EXPECT_EQ(Bit<uint8_t>::ShiftDown(0x0A, 0), 0x0A);
}

// Tests the lowest bit shifted out and the highest shifted to the bottom, in 8
// and in 16 bits.
TEST(BitTest, DropsTheBitsShiftedDownBeyondTheBottom) {
  EXPECT_EQ(Bit<uint8_t>::ShiftDown(0x81, 1), 0x40);
  EXPECT_EQ(Bit<uint8_t>::ShiftDown(0xC0, 7), 0x01);
  EXPECT_EQ(Bit<uint16_t>::ShiftDown(0x8001, 15), 0x0001);
}

// Tests a volatile byte, as a register is, with bits outside the mask set.
TEST(BitTest, SetsBitsOfATargetAndLeavesTheOthers) {
  uint8_t volatile target{0x81};

  Bit<uint8_t>::SetBits(target, 0x0C);

  EXPECT_EQ(target, 0x8D);
}

// Tests a volatile byte of every bit set, of which both ends are cleared.
TEST(BitTest, ClearsBitsOfATargetAndLeavesTheOthers) {
  uint8_t volatile target{0xFF};

  Bit<uint8_t>::ClearBits(target, 0x81);

  EXPECT_EQ(target, 0x7E);
}

// Tests a volatile byte whose group holds another value, so that bits of the
// group are set and others cleared, and the bits outside it kept.
TEST(BitTest, WritesAGroupOfATargetAndLeavesTheOthers) {
  uint8_t volatile target{0xA5};

  Bit<uint8_t>::WriteBitGroup(target, 0x0F, 0x03);

  EXPECT_EQ(target, 0xA3);
}

// Tests a group value with bits beyond the mask, which are cut off, not
// or'ed into the target.
TEST(BitTest, WritesNoBitOfAGroupOutsideItsMask) {
  uint8_t volatile target{0x00};

  Bit<uint8_t>::WriteBitGroup(target, 0x0F, 0xFF);

  EXPECT_EQ(target, 0x0F);
}

}  // namespace
}  // namespace utl_test
