// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the tests of test/unit/utl/charconv_test.cpp share.

#ifndef UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_CHARCONV_FIXTURE_H_
#define UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_CHARCONV_FIXTURE_H_

#include <utl/array.h>
#include <utl/charconv.h>
#include <utl/status.h>

#include <charconv>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>

namespace utl_test {

// What to_chars() writes for `value`, or the error as "error".
template <typename T>
std::string Written(T value, uint8_t base = 10, size_t size = 24) {
  utl::array<char, 24> buffer{};
  auto const end{
      utl::to_chars(buffer.data(), buffer.data() + size, value, base)};
  if (!end.IsOk()) {
    return "error";
  }
  return std::string(buffer.data(), end.value());
}

// What from_chars() reads from `text`, and how many chars it took, on an
// error as well.
template <typename T>
struct Read {
  utl::Status status;
  T value{};
  size_t taken{0};
};
template <typename T>
Read<T> ReadFrom(char const* text, uint8_t base = 10, T initial = T{7}) {
  T value{initial};
  size_t const size{std::char_traits<char>::length(text)};
  utl::from_chars_result const result{
      utl::from_chars(text, text + size, value, base)};
  return Read<T>{result.ec, value, static_cast<size_t>(result.ptr - text)};
}

// What from_chars() reads into a float from [text, text + size), size the
// whole text by default; the value is 7 where nothing was read.
inline Read<float> ReadFloat(char const* text,
                             size_t size = std::numeric_limits<size_t>::max()) {
  if (size == std::numeric_limits<size_t>::max()) {
    size = std::char_traits<char>::length(text);
  }
  float value{7.0F};
  utl::from_chars_result const result{
      utl::from_chars(text, text + size, value)};
  return Read<float>{result.ec, value, static_cast<size_t>(result.ptr - text)};
}
inline Read<float> ReadFloat(std::string const& text) {
  return ReadFloat(text.c_str());
}

// What the standard reads from `text`, which from_chars() promises to read
// alike; 7 where it reads nothing.
inline float Standard(std::string const& text) {
  float value{7.0F};
  static_cast<void>(
      std::from_chars(text.data(), text.data() + text.size(), value));
  return value;
}

}  // namespace utl_test

#endif  // UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_CHARCONV_FIXTURE_H_
