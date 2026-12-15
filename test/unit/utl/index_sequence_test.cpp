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

TEST(IndexSequenceTest, CountsUpFromZero) {
  static_assert(std::is_same_v<MakeIndexSequence<3>, IndexSequence<0, 1, 2>>,
                "three indices, from 0");
}

TEST(IndexSequenceTest, OfOneIsZero) {
  static_assert(std::is_same_v<MakeIndexSequence<1>, IndexSequence<0>>,
                "one index, 0");
}

TEST(IndexSequenceTest, OfZeroIsEmpty) {
  static_assert(std::is_same_v<MakeIndexSequence<0>, IndexSequence<>>,
                "no index");
}

// The most a group needs: 255 codes and kCount.
TEST(IndexSequenceTest, ReachesTheLastCodeOfAGroup) {
  using Last = MakeIndexSequence<256>;
  static_assert(!std::is_same_v<Last, IndexSequence<>>, "made");
}

}  // namespace
}  // namespace utl_test
