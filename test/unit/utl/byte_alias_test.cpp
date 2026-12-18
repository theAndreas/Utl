// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * `byte`: it aliases an object of another type, as std::byte does. Built with
 * -O2 (CMakeLists.txt), as only an optimizer that tells objects apart by their
 * types shows it; without optimization, the case passes for any type.
 */

#include <gtest/gtest.h>
#include <utl/byte.h>

#include "test/support/fixtures/unit/utl/byte_alias_fixture.h"

namespace utl_test {
namespace {

/*!
 * Test that a write through a byte* into the int itself is seen by the read
 * of the int after it, which gives 0, not the 1 an optimizer would keep.
 */
TEST(ByteTest, AliasesAnObjectOfAnotherType) {
  int number{0};
  // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): the case
  auto* const bytes{reinterpret_cast<utl::byte*>(&number)};

  EXPECT_EQ(WriteThroughBoth(&number, bytes), 0);
}

}  // namespace
}  // namespace utl_test
