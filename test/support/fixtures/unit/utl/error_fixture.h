// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the tests of test/unit/utl/error_test.cpp share.

#ifndef UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_ERROR_FIXTURE_H_
#define UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_ERROR_FIXTURE_H_

#include <gtest/gtest.h>
#include <utl/error.h>
#include <utl/error_group.h>

#include <cstddef>
#include <string>

#include "test/support/alpha_error.h"
#include "test/support/string_print.h"

namespace utl_test {

using utl::Error;
using utl::ErrorGroup;

inline constexpr utl::ErrorGroup kAlpha{kAlphaErrorGroup};

inline std::string Printed(utl::Error const& error) {
  StringPrint out;
  size_t const count{error.PrintTo(out)};
  EXPECT_EQ(count, out.text.size());
  return out.text;
}

// A table made when compiled, so that it can lie in flash, and the name of its
// group.
inline constexpr char kConstantName[] = "constant";
inline constexpr utl::ErrorTable<AlphaError> kConstantTable{kConstantName};

}  // namespace utl_test

#endif  // UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_ERROR_FIXTURE_H_
