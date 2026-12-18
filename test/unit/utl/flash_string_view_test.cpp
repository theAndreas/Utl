// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * flash_string_view, and how it meets a string_view. On the host flash is
 * RAM, so these tests check the logic; that flash is read with pgm_read is
 * what SelfCheck checks in simavr.
 */

#include <Arduino.h>
#include <gtest/gtest.h>
#include <utl/flash_string_view.h>
#include <utl/string_view.h>

#include "test/support/fixtures/unit/utl/flash_string_view_fixture.h"

namespace utl_test {
namespace {

/*!
 * Test that a view of a text of F() has its size and its chars, and that one
 * of a pointer and a size ends before the text does.
 */
TEST(FlashStringViewTest, ReadsFlash) {
  flash_string_view const keyword{F("text=")};
  EXPECT_EQ(keyword.size(), 5u);
  EXPECT_EQ(keyword.length(), 5u);
  EXPECT_FALSE(keyword.empty());
  EXPECT_TRUE(flash_string_view{}.empty());
  EXPECT_EQ(keyword[4], '=');
  EXPECT_EQ(keyword.front(), 't');
  EXPECT_EQ(keyword.back(), '=');
  EXPECT_EQ(reinterpret_cast<char const*>(keyword.data())[0], 't');
  EXPECT_EQ((flash_string_view{F("text="), 4}), F("text"));
}

/*!
 * Test that a range-based for over the view reads each char of the text
 * once: both t of "text=" are counted.
 */
TEST(FlashStringViewTest, Iterates) {
  int ts{0};
  for (char const c : flash_string_view{F("text=")}) {
    if (c == 't') {
      ++ts;
    }
  }
  EXPECT_EQ(ts, 2);
}

/*!
 * Test that a view in flash finds and takes as a string_view does.
 *
 * - a part, and one that starts beyond the end, an error
 * - a char and a text of RAM, from the start and from a position
 * - npos for one not there, and for a text longer than the view
 * - the char at an index, and an error at the end
 */
TEST(FlashStringViewTest, SubstrFindAndAt) {
  flash_string_view const keyword{F("text=")};
  EXPECT_EQ(keyword.substr(0, 4).value(), F("text"));
  EXPECT_EQ(keyword.substr(1).value(), F("ext="));
  EXPECT_EQ(keyword.substr(6).status(), IndexError::kOutOfRange);
  EXPECT_EQ(keyword.find('='), 4u);
  EXPECT_EQ(keyword.find('t', 1), 3u);
  EXPECT_EQ(keyword.find('z'), flash_string_view::npos);
  EXPECT_EQ(keyword.find("xt"), 2u);
  EXPECT_EQ(keyword.find("t", 1), 3u);
  EXPECT_EQ(keyword.find("zz"), flash_string_view::npos);
  EXPECT_EQ(keyword.find("text=!"), flash_string_view::npos);
  EXPECT_EQ(keyword.at(0).ValueOr(0), 't');
  EXPECT_EQ(keyword.at(5).status(), IndexError::kOutOfRange);
}

/*!
 * Test that two texts that both lie in flash compare: the same as equal, one
 * that differs in a char and a prefix as unequal.
 */
TEST(FlashStringViewTest, ComparesWithFlash) {
  flash_string_view const keyword{F("text=")};
  EXPECT_EQ(keyword, F("text="));
  EXPECT_NE(keyword, F("text!"));
  EXPECT_NE(keyword, F("text"));
}

/*!
 * Test that a text in flash meets one in RAM, as a sketch matches a line it
 * read against its keywords.
 *
 * - a string_view starts or ends with a text of flash, or not, as if shorter
 * - a view in flash starts or ends with a text of RAM, or not
 * - == and != take a string_view and a text of flash on either side
 */
TEST(FlashStringViewTest, MeetsRam) {
  string_view const line{"text=Hi"};
  flash_string_view const keyword{F("text=")};
  EXPECT_TRUE(line.starts_with(keyword));
  EXPECT_FALSE(line.starts_with(F("clear")));
  EXPECT_FALSE(string_view{"tex"}.starts_with(keyword));
  EXPECT_TRUE(keyword.starts_with("tex"));
  EXPECT_FALSE(keyword.starts_with("text=Hi"));
  EXPECT_FALSE(keyword.starts_with("tez"));
  EXPECT_TRUE(line.ends_with(F("Hi")));
  EXPECT_FALSE(line.ends_with(F("Ho")));
  EXPECT_FALSE(string_view{"i"}.ends_with(F("Hi")));
  EXPECT_TRUE(keyword.ends_with("t="));
  EXPECT_FALSE(keyword.ends_with("text=!"));
  EXPECT_FALSE(keyword.ends_with("x="));
  EXPECT_TRUE(line.substr(5).value() == F("Hi"));
  EXPECT_TRUE(F("Hi") == line.substr(5).value());
  EXPECT_TRUE(line != F("text="));
  EXPECT_TRUE(F("text=") != line);
  EXPECT_FALSE(line == F("text=Ho"));
}

}  // namespace
}  // namespace utl_test
