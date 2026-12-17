// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the tests of test/unit/utl/bitset_test.cpp share.

#ifndef UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_BITSET_FIXTURE_H_
#define UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_BITSET_FIXTURE_H_

#include <stddef.h>
#include <utl/bitset.h>

#include <ostream>

namespace utl {

// A bitset that fails a test prints as its bits, the highest first, as
// std::bitset prints.
template <size_t N>
void PrintTo(bitset<N> const& bits, std::ostream* out) {
  size_t position{N};
  while (position > 0u) {
    --position;
    *out << (bits[position] ? '1' : '0');
  }
}

}  // namespace utl

namespace utl_test {

using utl::bitset;

}  // namespace utl_test

#endif  // UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_BITSET_FIXTURE_H_
