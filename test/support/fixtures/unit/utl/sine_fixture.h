// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the tests of test/unit/utl/sine_test.cpp share.

#ifndef UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_SINE_FIXTURE_H_
#define UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_SINE_FIXTURE_H_

#include <gtest/gtest.h>

#include <cstdint>
#include <ostream>
#include <string>

namespace utl_test {

// An angle in 256ths of a turn and its sine or cosine times 127, rounded.
struct AngleCase {
  char const* name;
  uint8_t angle;
  int8_t expected;
};

// The case's name, which ctest shows: GoogleTest would print the struct's
// bytes, its pointer to the name among them, which differ from run to run.
inline void PrintTo(AngleCase const& sample, std::ostream* out) {
  *out << sample.name;
}

inline std::string NameOfAngle(testing::TestParamInfo<AngleCase> const& info) {
  return info.param.name;
}

class SineTest : public testing::TestWithParam<AngleCase> {};

class CosineTest : public testing::TestWithParam<AngleCase> {};

}  // namespace utl_test

#endif  // UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_SINE_FIXTURE_H_
