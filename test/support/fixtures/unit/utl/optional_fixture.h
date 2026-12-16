// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the tests of test/unit/utl/optional_test.cpp share.

#ifndef UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_OPTIONAL_FIXTURE_H_
#define UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_OPTIONAL_FIXTURE_H_

#include <utl/array.h>
#include <utl/optional.h>

#include <cstddef>

namespace utl_test {

using utl::nullopt;
using utl::optional;

// Returns the index of `value` in {0, 1, 7}, or none.
inline utl::optional<int> Find(int value) {
  utl::array<int, 3> const values{{0, 1, 7}};
  for (size_t index{0}; index < values.size(); ++index) {
    if (values[index] == value) {
      return static_cast<int>(index);
    }
  }
  return utl::nullopt;
}

}  // namespace utl_test

#endif  // UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_OPTIONAL_FIXTURE_H_
