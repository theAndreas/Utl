// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// MakeIndexSequence: 0 to N - 1 as a pack, computed by the compiler alone.

#include <gtest/gtest.h>

#include <type_traits>

#include "test/support/fixtures/unit/utl/index_sequence_fixture.h"

namespace utl_test {
namespace {

/*!
 * Test that a sequence of three indices, enough to show where they start and
 * in which order, counts up 0, 1, 2.
 */
TEST(IndexSequenceTest, CountsUpFromZero) {
  static_assert(std::is_same_v<MakeIndexSequence<3>, IndexSequence<0, 1, 2>>,
                "three indices, from 0");
}

/*!
 * Test that the shortest sequence that is not empty, made in a single step
 * before the recursion ends, holds 0 alone.
 */
TEST(IndexSequenceTest, OfOneIsZero) {
  static_assert(std::is_same_v<MakeIndexSequence<1>, IndexSequence<0>>,
                "one index, 0");
}

/*!
 * Test that a length of 0 ends the recursion at once with an empty pack.
 */
TEST(IndexSequenceTest, OfZeroIsEmpty) {
  static_assert(std::is_same_v<MakeIndexSequence<0>, IndexSequence<>>,
                "no index");
}

/*!
 * Test that a sequence of 256 is made, the most a group needs, 255 codes and
 * kCount, as each index takes the compiler a level of templates.
 */
TEST(IndexSequenceTest, ReachesTheLastCodeOfAGroup) {
  using Last = MakeIndexSequence<256>;
  static_assert(!std::is_same_v<Last, IndexSequence<>>, "made");
}

}  // namespace
}  // namespace utl_test
