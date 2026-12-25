// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Xorshift32: the numbers of a seed, and those below a bound.

#include <gtest/gtest.h>
#include <utl/xorshift32.h>

#include <cstdint>

#include "test/support/fixtures/unit/utl/xorshift32_fixture.h"

namespace utl_test {
namespace {

/*!
 * Test that a seed of 0, which stands in for the state of Marsaglia's paper,
 * gives the first three numbers the paper gives.
 */
TEST(Xorshift32Test, GivesTheNumbersOfMarsagliasPaperForASeedOfZero) {
  utl::Xorshift32 random{kSeedOfThePaper};

  uint32_t const first{random()};
  uint32_t const second{random()};
  uint32_t const third{random()};

  EXPECT_EQ(first, 723471715u);
  EXPECT_EQ(second, 2497366906u);
  EXPECT_EQ(third, 2064144800u);
}

/*!
 * Test that a seed of 1 is mixed first, times 0x9E3779B9, and the numbers
 * start from that state.
 */
TEST(Xorshift32Test, GivesTheNumbersOfASeedOfOne) {
  utl::Xorshift32 random{1u};

  uint32_t const first{random()};
  uint32_t const second{random()};
  uint32_t const third{random()};

  EXPECT_EQ(first, 1359758873u);
  EXPECT_EQ(second, 3761132862u);
  EXPECT_EQ(third, 2075758394u);
}

/*!
 * Test that two seeds next to each other, as analogRead() gives them, give
 * first numbers that lie far apart.
 */
TEST(Xorshift32Test, MixesNeighbouringSeeds) {
  utl::Xorshift32 random{500u};
  utl::Xorshift32 neighbour{501u};

  uint32_t const first{random()};
  uint32_t const neighbours_first{neighbour()};

  EXPECT_EQ(first, 1301786893u);
  EXPECT_EQ(neighbours_first, 174748565u);
}

/*!
 * Test that a generator of a seed of 1 that the compiler makes gives the
 * first number of one made at run time.
 */
TEST(Xorshift32Test, IsMadeWhenCompiling) {
  // Made when compiling, as a global generator of a sketch is (M-5).
  constexpr utl::Xorshift32 kMadeWhenCompiling{1u};
  utl::Xorshift32 random{kMadeWhenCompiling};

  EXPECT_EQ(random(), 1359758873u);
}

/*!
 * Test that a bound of 10 on the paper's first number gives 5, as
 * 723471715 % 10 is 5.
 */
TEST(Xorshift32Test, DrawsANumberBelowTheBound) {
  utl::Xorshift32 random{kSeedOfThePaper};

  EXPECT_EQ(random.Below(10u), 5u);
}

/*!
 * Test that a bound of 1, the least that leaves a number to draw, gives 0.
 */
TEST(Xorshift32Test, DrawsZeroBelowABoundOfOne) {
  utl::Xorshift32 random{kSeedOfThePaper};

  EXPECT_EQ(random.Below(1u), 0u);
}

/*!
 * Test that a bound of 0, below which no number lies, gives 0, as
 * documented, instead of dividing by 0.
 */
TEST(Xorshift32Test, DrawsZeroForABoundOfZero) {
  utl::Xorshift32 random{kSeedOfThePaper};

  EXPECT_EQ(random.Below(0u), 0u);
}

/*!
 * Test that the largest bound, above every number but 2^32 - 1, gives the
 * paper's first number as it is.
 */
TEST(Xorshift32Test, DrawsTheNumberItselfBelowTheLargestBound) {
  utl::Xorshift32 random{kSeedOfThePaper};

  EXPECT_EQ(random.Below(0xFFFFFFFFu), 723471715u);
}

}  // namespace
}  // namespace utl_test
