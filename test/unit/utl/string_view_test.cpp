// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// string_view: a view of text in RAM.

#include <gtest/gtest.h>
#include <utl/string_view.h>

#include "test/support/fixtures/unit/utl/string_view_fixture.h"

namespace utl_test {
namespace {

/*!
 * Test that a view of a string literal ends at its null character, and that
 * it compares equal to its text and unequal to texts that differ in a char or
 * in their length.
 */
TEST(StringViewTest, OfAString) {
  string_view const line{"text=Hi"};
  EXPECT_EQ(line.size(), 7u);
  EXPECT_EQ(line.length(), 7u);
  EXPECT_FALSE(line.empty());
  EXPECT_TRUE(string_view{}.empty());
  EXPECT_EQ(line, "text=Hi");
  EXPECT_NE(line, "text=Ho");
  EXPECT_NE(line, "text");
  EXPECT_EQ(line[0], 't');
  EXPECT_EQ(line.front(), 't');
  EXPECT_EQ(line.back(), 'i');
  EXPECT_EQ(line.end() - line.begin(), 7);
  EXPECT_EQ((string_view{line.data(), 4}), "text");
}

/*!
 * Test that a prefix and a suffix that match are found, and neither one that
 * differs in a char nor one longer than the view, which must not read beyond
 * it.
 */
TEST(StringViewTest, StartsAndEndsWith) {
  string_view const line{"text=Hi"};
  EXPECT_TRUE(line.starts_with("text="));
  EXPECT_FALSE(line.starts_with("texts"));
  EXPECT_FALSE(line.starts_with("text=Hi!"));
  EXPECT_TRUE(line.ends_with("Hi"));
  EXPECT_FALSE(line.ends_with("Ho"));
  EXPECT_FALSE(line.ends_with("text=Hi!"));
}

/*!
 * Test that a char and a text are each found from the start and from a
 * position past their first match, and that one not found gives npos, as a
 * text longer than the view does too.
 */
TEST(StringViewTest, Find) {
  string_view const line{"text=Hi"};
  EXPECT_EQ(line.find('='), 4u);
  EXPECT_EQ(line.find('t', 1), 3u);
  EXPECT_EQ(line.find('x', 4), string_view::npos);
  EXPECT_EQ(line.find("Hi"), 5u);
  EXPECT_EQ(line.find("t", 1), 3u);
  EXPECT_EQ(line.find("Ho"), string_view::npos);
  EXPECT_EQ(line.find("text=Hi!"), string_view::npos);
}

/*!
 * Test that a part and a char within the view are given, and that at its end
 * a part is empty and one beyond it is an error, as the char at the end is.
 */
TEST(StringViewTest, SubstrAndAt) {
  string_view const line{"text=Hi"};
  EXPECT_EQ(line.substr(5).ValueOr(""), "Hi");
  EXPECT_EQ(line.substr(1, 3).ValueOr(""), "ext");
  EXPECT_TRUE(line.substr(7).value().empty());
  EXPECT_EQ(line.substr(8).status(), IndexError::kOutOfRange);
  EXPECT_EQ(line.at(0).ValueOr(0), 't');
  EXPECT_EQ(line.at(7).status(), IndexError::kOutOfRange);
}

/*!
 * Test that a copy of the view is made shorter at either end, as a parser
 * takes off what it has read, while the text itself stays.
 */
TEST(StringViewTest, RemovePrefixAndSuffix) {
  string_view const line{"text=Hi"};
  string_view trimmed{line};
  trimmed.remove_prefix(5);
  EXPECT_EQ(trimmed, "Hi");
  trimmed = line;
  trimmed.remove_suffix(3);
  EXPECT_EQ(trimmed, "text");
}

/*!
 * Test that texts that differ in a char are ordered by it, and a prefix before
 * the longer text, and that a char above 0x7f orders after 'z', as a signed
 * char would not.
 */
TEST(StringViewTest, CompareOrdersAsUnsignedChar) {
  EXPECT_LT(string_view{"abc"}, "abd");
  EXPECT_LT(string_view{"ab"}, "abc");
  EXPECT_GT(string_view{"b"}, "abc");
  EXPECT_LE(string_view{"ab"}, "ab");
  EXPECT_GE(string_view{"b"}, "a");
  EXPECT_EQ(string_view{"ab"}.compare("ab"), 0);
  EXPECT_GT(string_view{"abc"}.compare("ab"), 0);
  EXPECT_GT(string_view{"\xe4"}, "z");
}

}  // namespace
}  // namespace utl_test
