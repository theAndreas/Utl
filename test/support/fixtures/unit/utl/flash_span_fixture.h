// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the tests of test/unit/utl/flash_span_test.cpp share.

#ifndef UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_FLASH_SPAN_FIXTURE_H_
#define UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_FLASH_SPAN_FIXTURE_H_

#include <avr/pgmspace.h>
#include <utl/flash_span.h>

#include <cstdint>
#include <vector>

namespace utl_test {

// Elements of each width that is read apart: 1, 2 and 4 bytes, and 3, which
// memcpy_P() reads; one without a default constructor.
struct Color {
  uint8_t red;
  uint8_t green;
  uint8_t blue;
};

// Named apart from the Pin of other tests, as the fixtures of all tests share
// one program.
struct PinNumber {
  explicit constexpr PinNumber(uint8_t number_in) : number{number_in} {}
  uint8_t number;
};

// NOLINTNEXTLINE(modernize-avoid-c-arrays)
inline constexpr uint8_t kRows[] PROGMEM{0x3c, 0x42, 0xa5, 0x81};
// NOLINTNEXTLINE(modernize-avoid-c-arrays)
inline constexpr uint16_t kSteps[] PROGMEM{100, 200, 400};
// NOLINTNEXTLINE(modernize-avoid-c-arrays)
inline constexpr Color kColors[] PROGMEM{{255, 0, 0}, {0, 128, 255}};
// NOLINTNEXTLINE(modernize-avoid-c-arrays)
inline constexpr PinNumber kPins[] PROGMEM{PinNumber{2}, PinNumber{13}};

// The elements of `elements`, each read in turn by a range-based for.
template <typename T>
std::vector<T> ReadAll(utl::flash_span<T> elements) {
  std::vector<T> read;
  for (T const element : elements) {
    read.push_back(element);
  }
  return read;
}

}  // namespace utl_test

#endif  // UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_FLASH_SPAN_FIXTURE_H_
