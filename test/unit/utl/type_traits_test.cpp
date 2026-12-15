// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// is_base_of: whether a class is a base of another, as std::is_base_of, with
// which each case is compared.

#include <gtest/gtest.h>
#include <utl/type_traits.h>

#include "test/support/fixtures/unit/utl/type_traits_fixture.h"

namespace utl_test {
namespace {

// Tests a class with a public base of its own, the case the trait is for.
TEST(IsBaseOfTest, IsTrueOfABase) { EXPECT_TRUE((IsBaseOf<Base, Derived>())); }

// Tests a base two steps up, which the class's own list of bases does not
// name.
TEST(IsBaseOfTest, IsTrueOfABaseOfABase) {
  struct Grandchild : Derived {};

  EXPECT_TRUE((IsBaseOf<Base, Grandchild>()));
}

// Tests a private base, to which no pointer converts outside the class, but
// which is a base all the same.
TEST(IsBaseOfTest, IsTrueOfAPrivateBase) {
  class Hidden : Base {};

  EXPECT_TRUE((IsBaseOf<Base, Hidden>()));
}

// Tests a base reached along two paths, to which no pointer converts, as it is
// ambiguous, but which is a base all the same.
TEST(IsBaseOfTest, IsTrueOfAnAmbiguousBase) {
  struct Left : Base {};
  struct Right : Base {};
  struct Diamond : Left, Right {};

  EXPECT_TRUE((IsBaseOf<Base, Diamond>()));
}

// Tests a class and itself, which the standard counts as its own base.
TEST(IsBaseOfTest, IsTrueOfTheSameClass) {
  EXPECT_TRUE((IsBaseOf<Base, Base>()));
}

// Tests a const base and a volatile class, whose qualifiers change nothing.
TEST(IsBaseOfTest, IsTrueOfAConstOrVolatileClass) {
  EXPECT_TRUE((IsBaseOf<Base const, Derived volatile>()));
}

// Tests the two classes the other way round: a base does not derive from the
// class that derives from it.
TEST(IsBaseOfTest, IsFalseOfADerivedClass) {
  EXPECT_FALSE((IsBaseOf<Derived, Base>()));
}

// Tests a class with no base in common with the other.
TEST(IsBaseOfTest, IsFalseOfAnUnrelatedClass) {
  struct Unrelated {};

  EXPECT_FALSE((IsBaseOf<Base, Unrelated>()));
}

// Tests a union and itself, which, though a class type, is not its own base,
// as a union has no bases.
TEST(IsBaseOfTest, IsFalseOfTheSameUnion) {
  union Variant {
    int number;
    float ratio;
  };

  EXPECT_FALSE((IsBaseOf<Variant, Variant>()));
}

// Tests a type that is no class with itself, which the rule for a class and
// itself does not reach.
TEST(IsBaseOfTest, IsFalseOfTheSameTypeThatIsNoClass) {
  EXPECT_FALSE((IsBaseOf<int, int>()));
}

// Tests the value where the compiler computes it, both true and false.
TEST(IsBaseOfTest, IsAConstantExpression) {
  static_assert(utl::is_base_of<Base, Derived>::value, "a constant");
  static_assert(!utl::is_base_of<Derived, Base>::value, "a constant");
}

}  // namespace
}  // namespace utl_test
