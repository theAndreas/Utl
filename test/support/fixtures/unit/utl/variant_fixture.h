// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the tests of test/unit/utl/variant_test.cpp share.

#ifndef UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_VARIANT_FIXTURE_H_
#define UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_VARIANT_FIXTURE_H_

#include <gtest/gtest.h>
#include <utl/variant.h>

#include <cstdint>

namespace utl_test {

// Two messages, as an interrupt hands them to loop().
struct KeyPress {
  friend constexpr bool operator==(KeyPress a, KeyPress b) {
    return a.key == b.key;
  }

  uint8_t key;
};

struct Tick {
  friend constexpr bool operator==(Tick a, Tick b) { return a.ms == b.ms; }

  uint32_t ms;
};

using Event = utl::variant<KeyPress, Tick>;

// An alternative that is not trivially copyable, and counts how many of it
// live and how each came to be, so that a test sees every copy, move and
// destruction a variant makes.
struct Counted {
  static int alive;
  static int copies;
  static int moves;

  explicit Counted(int value_in) : value{value_in} { ++alive; }
  Counted(Counted const& other) : value{other.value} {
    ++alive;
    ++copies;
  }
  Counted(Counted&& other) noexcept : value{other.value} {
    other.value = -1;
    ++alive;
    ++moves;
  }
  Counted& operator=(Counted const&) = delete;
  Counted& operator=(Counted&&) = delete;
  ~Counted() { --alive; }

  friend bool operator==(Counted const& a, Counted const& b) {
    return a.value == b.value;
  }

  int value;
};
inline int Counted::alive{0};
inline int Counted::copies{0};
inline int Counted::moves{0};

using Mixed = utl::variant<uint8_t, Counted>;

// Neither copied nor moved, so that only emplace() puts it into a variant;
// made of two arguments, and counted as Counted is.
struct Pinned {
  static int alive;

  Pinned(KeyPress press_in, Tick tick_in) : press{press_in}, tick{tick_in} {
    ++alive;
  }
  Pinned(Pinned const&) = delete;
  Pinned(Pinned&&) = delete;
  Pinned& operator=(Pinned const&) = delete;
  Pinned& operator=(Pinned&&) = delete;
  ~Pinned() { --alive; }

  KeyPress press;
  Tick tick;
};
inline int Pinned::alive{0};

// Moved, never copied, as a type that owns what it holds; of 1 byte, so that
// the size of a variant of it shows every byte; counted as Pinned is.
struct MovedOnly {
  static int alive;

  explicit MovedOnly(uint8_t key_in) : key{key_in} { ++alive; }
  MovedOnly(MovedOnly const&) = delete;
  MovedOnly(MovedOnly&& other) noexcept : key{other.key} { ++alive; }
  MovedOnly& operator=(MovedOnly const&) = delete;
  MovedOnly& operator=(MovedOnly&&) = delete;
  ~MovedOnly() { --alive; }

  uint8_t key;
};
inline int MovedOnly::alive{0};

// Copied, never moved, as a type may declare it; counted as Pinned is.
struct CopiedOnly {
  static int alive;

  explicit CopiedOnly(uint8_t key_in) : key{key_in} { ++alive; }
  CopiedOnly(CopiedOnly const& other) : key{other.key} { ++alive; }
  CopiedOnly(CopiedOnly&&) = delete;
  CopiedOnly& operator=(CopiedOnly const&) = delete;
  CopiedOnly& operator=(CopiedOnly&&) = delete;
  ~CopiedOnly() { --alive; }

  uint8_t key;
};
inline int CopiedOnly::alive{0};

class VariantTest : public ::testing::Test {
 protected:
  void SetUp() override {
    Counted::alive = 0;
    Counted::copies = 0;
    Counted::moves = 0;
    Pinned::alive = 0;
    MovedOnly::alive = 0;
    CopiedOnly::alive = 0;
  }
  // Each alternative made was destroyed.
  void TearDown() override {
    EXPECT_EQ(Counted::alive, 0);
    EXPECT_EQ(Pinned::alive, 0);
    EXPECT_EQ(MovedOnly::alive, 0);
    EXPECT_EQ(CopiedOnly::alive, 0);
  }
};

}  // namespace utl_test

#endif  // UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_VARIANT_FIXTURE_H_
