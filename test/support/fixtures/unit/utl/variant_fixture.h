// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the tests of test/unit/utl/variant_test.cpp share.

#ifndef UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_VARIANT_FIXTURE_H_
#define UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_VARIANT_FIXTURE_H_

#include <gtest/gtest.h>
#include <utl/overload.h>
#include <utl/variant.h>
#include <utl/variant_error.h>

#include <cstdint>

namespace utl_test {

using utl::monostate;
using utl::Overload;
using utl::variant;
using utl::VariantError;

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

/*
 * An alternative that is not trivially copyable, and counts how many of it
 * live and how each came to be, so that a test sees every copy, move and
 * destruction a variant makes.
 */
struct CountedAlternative {
  static int alive;
  static int copies;
  static int moves;

  explicit CountedAlternative(int value_in) : value{value_in} { ++alive; }
  CountedAlternative(CountedAlternative const& other) : value{other.value} {
    ++alive;
    ++copies;
  }
  CountedAlternative(CountedAlternative&& other) noexcept : value{other.value} {
    other.value = -1;
    ++alive;
    ++moves;
  }
  CountedAlternative& operator=(CountedAlternative const&) = delete;
  CountedAlternative& operator=(CountedAlternative&&) = delete;
  ~CountedAlternative() { --alive; }

  friend bool operator==(CountedAlternative const& a,
                         CountedAlternative const& b) {
    return a.value == b.value;
  }

  int value;
};
inline int CountedAlternative::alive{0};
inline int CountedAlternative::copies{0};
inline int CountedAlternative::moves{0};

using Mixed = utl::variant<uint8_t, CountedAlternative>;

// Neither copied nor moved, so that only emplace() puts it into a variant;
// made of two arguments, and counted as CountedAlternative is.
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

inline void DoNothing() {}

/*
 * A vector of GCC and clang: an odd type, of no class and no number, which
 * the rule of a bool alternative must not stop the build at, beside a bool or
 * not.
 */
using Lanes = uint8_t __attribute__((vector_size(4)));

/*
 * What an == may give, as the standard asks of an alternative: no bool, but
 * one it converts to. Of a Kind each, so that the == of two alternatives give
 * two types, neither of which converts to the other. Implicit, as the
 * conversion is what is tested (C-4).
 */
template <int Kind>
struct Verdict {
  // NOLINTNEXTLINE(google-explicit-constructor)
  constexpr operator bool() const { return equal; }  // NOLINT(runtime/explicit)

  bool equal;
};
struct MeasuredLength {
  friend constexpr Verdict<0> operator==(MeasuredLength a, MeasuredLength b) {
    return Verdict<0>{a.mm == b.mm};
  }

  uint16_t mm;
};
struct MeasuredWeight {
  friend constexpr Verdict<1> operator==(MeasuredWeight a, MeasuredWeight b) {
    return Verdict<1>{a.g == b.g};
  }

  uint16_t g;
};
using Measure = variant<MeasuredLength, MeasuredWeight>;

// A copy constructor of its own and the compiler's assignment, which GCC
// calls deprecated where it is named (-Wdeprecated-copy of -Wextra): the
// variant must not name it, or a build with -Werror stops at a warning from
// inside the library.
// NOLINTNEXTLINE(cppcoreguidelines-special-member-functions): C-3, the case
struct LegacyCopyable {
  static inline int copies{0};

  explicit LegacyCopyable(int value_in) : value{value_in} {}
  LegacyCopyable(LegacyCopyable const& other) : value{other.value} { ++copies; }

  int value;
};

class VariantTest : public ::testing::Test {
 protected:
  void SetUp() override {
    CountedAlternative::alive = 0;
    CountedAlternative::copies = 0;
    CountedAlternative::moves = 0;
    Pinned::alive = 0;
    MovedOnly::alive = 0;
    CopiedOnly::alive = 0;
  }
  // Each alternative made was destroyed.
  void TearDown() override {
    EXPECT_EQ(CountedAlternative::alive, 0);
    EXPECT_EQ(Pinned::alive, 0);
    EXPECT_EQ(MovedOnly::alive, 0);
    EXPECT_EQ(CopiedOnly::alive, 0);
  }
};

}  // namespace utl_test

#endif  // UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_VARIANT_FIXTURE_H_
