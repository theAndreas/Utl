// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the tests of test/unit/utl/all_any_of_test.cpp share.

#ifndef UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_ALL_ANY_OF_FIXTURE_H_
#define UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_ALL_ANY_OF_FIXTURE_H_

#include <avr/pgmspace.h>
#include <utl/array.h>

#include <cstdint>

namespace utl_test {

constexpr bool IsEven(uint8_t value) { return (value % 2u) == 0u; }

// A function object, which the standard takes as a predicate as well.
struct IsGreaterThan {
  uint8_t limit;

  constexpr bool operator()(uint8_t value) const { return value > limit; }
};

// A result that converts to bool only explicitly, as utl::optional does.
struct Answer {
  bool value;

  explicit operator bool() const { return value; }
};

inline Answer AnswerIsEven(uint8_t value) { return Answer{IsEven(value)}; }

// IsEven, counting its calls into `calls`, to show where a search stops.
inline auto CountingIsEven(uint8_t& calls) {
  return [&calls](uint8_t value) {
    ++calls;
    return IsEven(value);
  };
}

inline constexpr utl::array<uint8_t, 4> kEven{{2, 4, 6, 8}};
inline constexpr utl::array<uint8_t, 4> kOneOdd{{2, 4, 5, 8}};
inline constexpr utl::array<uint8_t, 4> kOdd{{1, 3, 5, 7}};
inline constexpr utl::array<uint8_t, 4> kLastEven{{1, 3, 5, 8}};
inline constexpr utl::array<uint8_t, 4> kLastOdd{{2, 4, 6, 7}};
// NOLINTNEXTLINE(modernize-avoid-c-arrays): a table in flash, as a sketch has
inline constexpr uint8_t kFlashEven[] PROGMEM{2, 4, 6, 8};

}  // namespace utl_test

#endif  // UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_ALL_ANY_OF_FIXTURE_H_
