// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// byte: it aliases an object of another type, as std::byte does. Built with
// -O2 (CMakeLists.txt), as only an optimizer that tells objects apart by their
// types shows it; without optimization, the case passes for any type.

#include <gtest/gtest.h>
#include <utl/byte.h>

namespace utl_test {
namespace {

/*
 * A write through a byte* into an int has to be seen by the next read of the
 * int. The compiler takes the int not to change by a write of another type,
 * unless that type may alias; the function stays out of line, so that the
 * compiler cannot see that both pointers point to the same.
 */
[[gnu::noinline]] int WriteThroughBoth(int* number, utl::byte* bytes) {
  *number = 1;
  *bytes = utl::byte{};
  return *number;
}

// Tests a byte* into the int itself, so that the read after the write through
// it gives 0, not the 1 an optimizer would keep.
TEST(ByteTest, AliasesAnObjectOfAnotherType) {
  int number{0};
  // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): the case
  auto* const bytes{reinterpret_cast<utl::byte*>(&number)};

  EXPECT_EQ(WriteThroughBoth(&number, bytes), 0);
}

}  // namespace
}  // namespace utl_test
