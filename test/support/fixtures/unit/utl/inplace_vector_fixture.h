// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the tests of test/unit/utl/inplace_vector_test.cpp share.

#ifndef UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_INPLACE_VECTOR_FIXTURE_H_
#define UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_INPLACE_VECTOR_FIXTURE_H_

#include <gtest/gtest.h>
#include <utl/index_error.h>
#include <utl/inplace_vector.h>

#include <cstdint>
#include <vector>

namespace utl_test {

using utl::IndexError;
using utl::inplace_vector;

// An element that is not trivially copyable, and counts how many of it
// live, so that each made is destroyed exactly once.
struct CountedElement {
  static inline int alive{0};

  // Implicit, so that a braced list of ints makes elements.
  // NOLINTNEXTLINE(google-explicit-constructor)
  CountedElement(int value_in)  // NOLINT(runtime/explicit)
      : value{value_in} {
    ++alive;
  }
  CountedElement(CountedElement const& other) : value{other.value} { ++alive; }
  CountedElement(CountedElement&& other) noexcept : value{other.value} {
    other.value = -1;
    ++alive;
  }
  CountedElement& operator=(CountedElement const&) = default;
  CountedElement& operator=(CountedElement&& other) & noexcept {
    value = other.value;
    other.value = -1;
    return *this;
  }
  ~CountedElement() { --alive; }

  friend bool operator==(CountedElement const& a, CountedElement const& b) {
    return a.value == b.value;
  }

  int value;
};

using Bytes = inplace_vector<uint8_t, 4>;
using Objects = inplace_vector<CountedElement, 4>;

inline std::vector<int> Values(
    utl::inplace_vector<CountedElement, 4> const& objects) {
  std::vector<int> values;
  for (CountedElement const& object : objects) {
    values.push_back(object.value);
  }
  return values;
}

class InplaceVectorTest : public ::testing::Test {
 protected:
  void SetUp() override { CountedElement::alive = 0; }
  // Each element made was destroyed.
  void TearDown() override { EXPECT_EQ(CountedElement::alive, 0); }
};

}  // namespace utl_test

#endif  // UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_INPLACE_VECTOR_FIXTURE_H_
