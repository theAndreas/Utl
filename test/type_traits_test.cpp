// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// is_base_of: whether a class is a base of another, as std::is_base_of, with
// which each case is compared.

#include <gtest/gtest.h>
#include <utl/type_traits.h>

#include <type_traits>

namespace utl_test {
namespace {

struct Base {};
struct Derived : Base {};
struct Grandchild : Derived {};
class Hidden : Base {};
struct Left : Base {};
struct Right : Base {};
struct Diamond : Left, Right {};
struct Unrelated {};
union Variant {
  int number;
  float ratio;
};

// Ours, and that the standard's says the same.
template <typename BaseType, typename DerivedType>
bool IsBaseOf() {
  bool const ours{utl::is_base_of<BaseType, DerivedType>::value};
  EXPECT_EQ(ours, (std::is_base_of_v<BaseType, DerivedType>));
  return ours;
}

TEST(IsBaseOfTest, IsTrueOfABase) { EXPECT_TRUE((IsBaseOf<Base, Derived>())); }

TEST(IsBaseOfTest, IsTrueOfABaseOfABase) {
  EXPECT_TRUE((IsBaseOf<Base, Grandchild>()));
}

TEST(IsBaseOfTest, IsTrueOfAPrivateBase) {
  EXPECT_TRUE((IsBaseOf<Base, Hidden>()));
}

TEST(IsBaseOfTest, IsTrueOfAnAmbiguousBase) {
  EXPECT_TRUE((IsBaseOf<Base, Diamond>()));
}

TEST(IsBaseOfTest, IsTrueOfTheSameClass) {
  EXPECT_TRUE((IsBaseOf<Base, Base>()));
}

TEST(IsBaseOfTest, IsTrueOfAConstOrVolatileClass) {
  EXPECT_TRUE((IsBaseOf<Base const, Derived volatile>()));
}

TEST(IsBaseOfTest, IsFalseOfADerivedClass) {
  EXPECT_FALSE((IsBaseOf<Derived, Base>()));
}

TEST(IsBaseOfTest, IsFalseOfAnUnrelatedClass) {
  EXPECT_FALSE((IsBaseOf<Base, Unrelated>()));
}

TEST(IsBaseOfTest, IsFalseOfTheSameUnion) {
  EXPECT_FALSE((IsBaseOf<Variant, Variant>()));
}

TEST(IsBaseOfTest, IsFalseOfTheSameTypeThatIsNoClass) {
  EXPECT_FALSE((IsBaseOf<int, int>()));
}

TEST(IsBaseOfTest, IsAConstantExpression) {
  static_assert(utl::is_base_of<Base, Derived>::value, "a constant");
  static_assert(!utl::is_base_of<Derived, Base>::value, "a constant");
}

}  // namespace
}  // namespace utl_test
