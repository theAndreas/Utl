// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// MakeIndexSequence: 0 to N - 1 as a pack, computed by the compiler alone.

#include <gtest/gtest.h>
#include <utl/internal/type_traits.h>

#include <type_traits>

namespace utl_test {
namespace {

using utl::internal::IndexSequence;
using utl::internal::MakeIndexSequence;

// Tests three indices, enough to show where they start and in which order.
TEST(IndexSequenceTest, CountsUpFromZero) {
  static_assert(std::is_same_v<MakeIndexSequence<3>, IndexSequence<0, 1, 2>>,
                "three indices, from 0");
}

// Tests the shortest sequence that is not empty, made in a single step before
// the recursion ends.
TEST(IndexSequenceTest, OfOneIsZero) {
  static_assert(std::is_same_v<MakeIndexSequence<1>, IndexSequence<0>>,
                "one index, 0");
}

// Tests a length of 0, where the recursion ends at once with an empty pack.
TEST(IndexSequenceTest, OfZeroIsEmpty) {
  static_assert(std::is_same_v<MakeIndexSequence<0>, IndexSequence<>>,
                "no index");
}

// Tests the most a group needs, 255 codes and kCount, as each index takes the
// compiler a level of templates.
TEST(IndexSequenceTest, ReachesTheLastCodeOfAGroup) {
  using Last = MakeIndexSequence<256>;
  static_assert(!std::is_same_v<Last, IndexSequence<>>, "made");
}

}  // namespace
}  // namespace utl_test
