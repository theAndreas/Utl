// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the tests of test/unit/utl/reference_wrapper_test.cpp share.

#ifndef UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_REFERENCE_WRAPPER_FIXTURE_H_
#define UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_REFERENCE_WRAPPER_FIXTURE_H_

#include <utl/reference_wrapper.h>

#include <type_traits>
#include <utility>

namespace utl_test {

using utl::reference_wrapper;

// A class and one derived from it, named apart from the Base and Derived of
// other tests, as the fixtures of all tests share one program.
struct WrappedBase {
  int id{0};
};
struct WrappedDerived : WrappedBase {};

// Whether ref() or cref() takes an argument of type T, so that the deleted
// overloads for an rvalue can be checked at compile time.
template <typename T, typename = void>
struct RefTakesImpl : std::false_type {};
template <typename T>
struct RefTakesImpl<T, std::void_t<decltype(utl::ref(std::declval<T>()))>>
    : std::true_type {};
template <typename T>
inline constexpr bool kRefTakes{RefTakesImpl<T>::value};

template <typename T, typename = void>
struct CrefTakesImpl : std::false_type {};
template <typename T>
struct CrefTakesImpl<T, std::void_t<decltype(utl::cref(std::declval<T>()))>>
    : std::true_type {};
template <typename T>
inline constexpr bool kCrefTakes{CrefTakesImpl<T>::value};

}  // namespace utl_test

#endif  // UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_REFERENCE_WRAPPER_FIXTURE_H_
