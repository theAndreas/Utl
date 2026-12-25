// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the tests of test/unit/utl/utf8_test.cpp share.

#ifndef UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_UTF8_FIXTURE_H_
#define UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_UTF8_FIXTURE_H_

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <ostream>
#include <string>

namespace utl_test {

// A text, the code point decoded at its start, and the bytes it took.
struct DecodeCase {
  char const* name;
  char const* text;
  uint32_t code_point;
  size_t length;
};

// The case's name, which ctest shows: GoogleTest would print the struct's
// bytes, its pointers among them, which differ from run to run.
inline void PrintTo(DecodeCase const& sample, std::ostream* out) {
  *out << sample.name;
}

inline std::string NameOfDecode(
    testing::TestParamInfo<DecodeCase> const& info) {
  return info.param.name;
}

class DecodeUtf8Test : public testing::TestWithParam<DecodeCase> {};

}  // namespace utl_test

#endif  // UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_UTF8_FIXTURE_H_
