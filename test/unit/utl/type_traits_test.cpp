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

/*!
 * Test that a public base of a class's own, the case the trait is for, is its
 * base.
 */
TEST(IsBaseOfTest, IsTrueOfABase) { EXPECT_TRUE((IsBaseOf<Parent, Child>())); }

/*!
 * Test that a base two steps up, which the class's own list of bases does not
 * name, is a base.
 */
TEST(IsBaseOfTest, IsTrueOfABaseOfABase) {
  struct Grandchild : Child {};

  EXPECT_TRUE((IsBaseOf<Parent, Grandchild>()));
}

/*!
 * Test that a private base, to which no pointer converts outside the class,
 * is a base all the same.
 */
TEST(IsBaseOfTest, IsTrueOfAPrivateBase) {
  class Hidden : Parent {};

  EXPECT_TRUE((IsBaseOf<Parent, Hidden>()));
}

/*!
 * Test that a base reached along two paths, to which no pointer converts, as
 * it is ambiguous, is a base all the same.
 */
TEST(IsBaseOfTest, IsTrueOfAnAmbiguousBase) {
  struct Left : Parent {};
  struct Right : Parent {};
  struct Diamond : Left, Right {};

  EXPECT_TRUE((IsBaseOf<Parent, Diamond>()));
}

/*!
 * Test that a class is its own base, as the standard counts it.
 */
TEST(IsBaseOfTest, IsTrueOfTheSameClass) {
  EXPECT_TRUE((IsBaseOf<Parent, Parent>()));
}

/*!
 * Test that the qualifiers of a const base and a volatile class change
 * nothing.
 */
TEST(IsBaseOfTest, IsTrueOfAConstOrVolatileClass) {
  EXPECT_TRUE((IsBaseOf<Parent const, Child volatile>()));
}

/*!
 * Test that a base, the two classes taken the other way round, does not
 * derive from the class that derives from it.
 */
TEST(IsBaseOfTest, IsFalseOfADerivedClass) {
  EXPECT_FALSE((IsBaseOf<Child, Parent>()));
}

/*!
 * Test that a class is no base of another with which it has no base in
 * common.
 */
TEST(IsBaseOfTest, IsFalseOfAnUnrelatedClass) {
  struct Unrelated {};

  EXPECT_FALSE((IsBaseOf<Parent, Unrelated>()));
}

/*!
 * Test that a union, though a class type, is not its own base, as a union
 * has no bases.
 */
TEST(IsBaseOfTest, IsFalseOfTheSameUnion) {
  union Variant {
    int number;
    float ratio;
  };

  EXPECT_FALSE((IsBaseOf<Variant, Variant>()));
}

/*!
 * Test that a type that is no class is not its own base, as the rule for a
 * class and itself does not reach it.
 */
TEST(IsBaseOfTest, IsFalseOfTheSameTypeThatIsNoClass) {
  EXPECT_FALSE((IsBaseOf<int, int>()));
}

/*!
 * Test that the compiler computes the value, both true and false.
 */
TEST(IsBaseOfTest, IsAConstantExpression) {
  static_assert(utl::is_base_of<Parent, Child>::value, "a constant");
  static_assert(!utl::is_base_of<Child, Parent>::value, "a constant");
}

}  // namespace
}  // namespace utl_test
