// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// kNullCharacter: the char that ends a string.

#include <gtest/gtest.h>
#include <utl/null_character.h>

#include <array>
#include <string>
#include <type_traits>

namespace utl_test {
namespace {

// A char, and the one whose value is 0, which no digit '0' is.
static_assert(std::is_same_v<decltype(utl::kNullCharacter), char const>);
static_assert(utl::kNullCharacter == 0);
static_assert(utl::kNullCharacter != '0');

TEST(NullCharacterTest, EndsAString) {
  std::array<char, 5> text{{'c', 'l', 'o', 'c', 'k'}};

  text[2] = utl::kNullCharacter;

  EXPECT_EQ(std::string{text.data()}, "cl");
}

}  // namespace
}  // namespace utl_test
