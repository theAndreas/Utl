// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the tests of test/unit/utl/type_traits_test.cpp share.

#ifndef UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_TYPE_TRAITS_FIXTURE_H_
#define UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_TYPE_TRAITS_FIXTURE_H_

#include <gtest/gtest.h>
#include <utl/type_traits.h>

#include <type_traits>

namespace utl_test {

struct Parent {};
struct Child : Parent {};

// Declared and never defined, so that it is not complete.
struct Incomplete;

struct Careful {
  explicit Careful() = default;
};

struct Sized {
  explicit Sized(int /*size*/) {}
};

struct NoConstructor {
  NoConstructor() = delete;
};

class PrivateConstructor {
  PrivateConstructor() = default;
};

struct NoDestructor {
  NoDestructor() = default;
  NoDestructor(NoDestructor const&) = delete;
  NoDestructor(NoDestructor&&) = delete;
  NoDestructor& operator=(NoDestructor const&) = delete;
  NoDestructor& operator=(NoDestructor&&) = delete;
  ~NoDestructor() = delete;
};

class PrivateDestructor {
 public:
  PrivateDestructor() = default;
  PrivateDestructor(PrivateDestructor const&) = delete;
  PrivateDestructor(PrivateDestructor&&) = delete;
  PrivateDestructor& operator=(PrivateDestructor const&) = delete;
  PrivateDestructor& operator=(PrivateDestructor&&) = delete;

 private:
  ~PrivateDestructor() = default;
};

class Abstract {
 public:
  Abstract() = default;
  Abstract(Abstract const&) = delete;
  Abstract(Abstract&&) = delete;
  Abstract& operator=(Abstract const&) = delete;
  Abstract& operator=(Abstract&&) = delete;
  virtual void Do() = 0;

 protected:
  ~Abstract() = default;
};

// Ours, and that the standard's says the same.
template <typename BaseType, typename DerivedType>
bool IsBaseOf() {
  bool const ours{utl::is_base_of<BaseType, DerivedType>::value};
  EXPECT_EQ(ours, (std::is_base_of_v<BaseType, DerivedType>));
  return ours;
}

template <typename First, typename Second>
bool IsSame() {
  bool const ours{utl::is_same<First, Second>::value};
  EXPECT_EQ(ours, (std::is_same_v<First, Second>));
  return ours;
}

template <typename Type>
bool IsDefaultConstructible() {
  bool const ours{utl::is_default_constructible<Type>::value};
  EXPECT_EQ(ours, std::is_default_constructible_v<Type>);
  return ours;
}

template <typename... Traits>
bool Conjunction() {
  bool const ours{utl::conjunction<Traits...>::value};
  EXPECT_EQ(ours, std::conjunction_v<Traits...>);
  return ours;
}

struct Holds {
  static constexpr bool value{true};
};
struct Fails {
  static constexpr bool value{false};
};

// A trait without a value, which does not compile once it is looked at.
struct NoTrait {};

}  // namespace utl_test

#endif  // UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_TYPE_TRAITS_FIXTURE_H_
