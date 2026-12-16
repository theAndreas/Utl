// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the tests of test/unit/utl/byte_alias_test.cpp share.

#ifndef UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_BYTE_ALIAS_FIXTURE_H_
#define UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_BYTE_ALIAS_FIXTURE_H_

#include <utl/byte.h>

namespace utl_test {

/*
 * A write through a byte* into an int has to be seen by the next read of the
 * int. The compiler takes the int not to change by a write of another type,
 * unless that type may alias; the function stays out of line, so that the
 * compiler cannot see that both pointers point to the same.
 */
[[gnu::noinline]] inline int WriteThroughBoth(int* number, utl::byte* bytes) {
  *number = 1;
  *bytes = utl::byte{};
  return *number;
}

}  // namespace utl_test

#endif  // UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_BYTE_ALIAS_FIXTURE_H_
