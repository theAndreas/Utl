// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the tests of test/unit/utl/charconv_test.cpp share.

#ifndef UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_CHARCONV_FIXTURE_H_
#define UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_CHARCONV_FIXTURE_H_

#include <gtest/gtest.h>
#include <utl/array.h>
#include <utl/charconv.h>
#include <utl/charconv_error.h>
#include <utl/status.h>

#include <charconv>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>

namespace utl_test {

using utl::CharconvError;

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

// Every value of a type of up to 16 bits, in each base that matters on a
// panel, written and read back.
template <typename T>
void RoundTripEveryValue(uint8_t base) {
  using Limits = std::numeric_limits<T>;
  // Sign-extended on purpose: every value of T, as an int64_t.
  // NOLINTNEXTLINE(bugprone-signed-char-misuse)
  for (int64_t i{Limits::min()}; i <= Limits::max(); ++i) {
    T const value{static_cast<T>(i)};
    utl::array<char, 20> buffer{};
    char* const end{
        utl::to_chars(buffer.data(), buffer.data() + buffer.size(), value, base)
            .value()};
    T back{};
    ASSERT_EQ(utl::from_chars(buffer.data(), end, back, base).ptr, end);
    ASSERT_EQ(back, value) << i << " base " << base;
  }
}

// A case of a parameterized suite: the name GoogleTest gives its test, and the
// text it reads.
struct TextCase {
  char const* name;
  char const* text;
};

// A case of a text out of range in a base, and the chars from_chars() takes of
// it.
struct OutOfRangeCase {
  char const* name;
  char const* text;
  uint8_t base;
  size_t taken;
};

// A case of a float out of range, and the chars from_chars() takes of it.
struct FloatOutOfRangeCase {
  char const* name;
  char const* text;
  size_t taken;
};

// A case of a base.
struct BaseCase {
  char const* name;
  uint8_t base;
};

// Names the test of a case by the case's name (testing.md TS-14).
struct CaseName {
  template <typename Case>
  std::string operator()(::testing::TestParamInfo<Case> const& info) const {
    return info.param.name;
  }
};

class FromCharsInvalidArgumentTest : public ::testing::TestWithParam<TextCase> {
};

class FromCharsOutOfRangeTest : public ::testing::TestWithParam<TextCase> {};

class FromCharsOutOfRangeEndTest
    : public ::testing::TestWithParam<OutOfRangeCase> {};

class FromCharsFloatOutOfRangeTest
    : public ::testing::TestWithParam<FloatOutOfRangeCase> {};

class FromCharsFloatInvalidArgumentTest
    : public ::testing::TestWithParam<TextCase> {};

class CharconvRoundTripTest : public ::testing::TestWithParam<BaseCase> {};

}  // namespace utl_test

#endif  // UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_CHARCONV_FIXTURE_H_
