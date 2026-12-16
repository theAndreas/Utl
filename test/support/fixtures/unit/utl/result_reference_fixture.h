// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the tests of test/unit/utl/result_reference_test.cpp share.

#ifndef UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_RESULT_REFERENCE_FIXTURE_H_
#define UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_RESULT_REFERENCE_FIXTURE_H_

#include <utl/array.h>
#include <utl/error.h>
#include <utl/result.h>
#include <utl/status.h>

#include <cstddef>
#include <type_traits>
#include <utility>

#include "test/support/beta_error.h"

namespace utl_test {

using utl::Error;
using utl::Result;
using utl::Status;

// Returns the element of `values` at `index`, or BetaError::kFirst.
inline utl::Result<int&> Get(utl::array<int, 3>& values, size_t index) {
  if (index >= values.size()) {
    return BetaError::kFirst;
  }
  return values[index];
}

// Whether ValueOr() takes an argument of type T, so that the deleted overload
// for a temporary can be checked at compile time.
template <typename T, typename = void>
struct ResultRefValueOrTakesImpl : std::false_type {};
template <typename T>
struct ResultRefValueOrTakesImpl<
    T, std::void_t<decltype(std::declval<Result<int&>>().ValueOr(
           std::declval<T>()))>> : std::true_type {};
template <typename T>
inline constexpr bool kResultRefValueOrTakes{
    ResultRefValueOrTakesImpl<T>::value};

}  // namespace utl_test

#endif  // UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_RESULT_REFERENCE_FIXTURE_H_
