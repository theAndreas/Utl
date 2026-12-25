// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// is_base_of, is_same, is_default_constructible and conjunction, each case
// compared with the standard's trait of that name.

#include <gtest/gtest.h>
#include <utl/type_traits.h>

#include <cstdint>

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

/*!
 * Test that a type is the same as itself.
 */
TEST(IsSameTest, IsTrueOfATypeAndItself) {
  EXPECT_TRUE((IsSame<uint16_t, uint16_t>()));
}

/*!
 * Test that two integers of one width, one of them signed, are two types.
 */
TEST(IsSameTest, IsFalseOfTwoTypes) {
  EXPECT_FALSE((IsSame<uint16_t, int16_t>()));
}

/*!
 * Test that const alone and a reference alone make another type.
 */
TEST(IsSameTest, CountsAConstAndAReference) {
  EXPECT_FALSE((IsSame<int, int const>()));
  EXPECT_FALSE((IsSame<int, int&>()));
}

/*!
 * Test that the compiler computes the value, both true and false.
 */
TEST(IsSameTest, IsAConstantExpression) {
  static_assert(utl::is_same<int, int>::value, "a constant");
  static_assert(!utl::is_same<int, char>::value, "a constant");
}

/*!
 * Test that a class without a constructor of its own, and a number, are made of
 * nothing.
 */
TEST(IsDefaultConstructibleTest, IsTrueOfATypeMadeOfNothing) {
  EXPECT_TRUE(IsDefaultConstructible<Parent>());
  EXPECT_TRUE(IsDefaultConstructible<int>());
}

/*!
 * Test that an explicit default constructor counts, as `T()` calls it.
 */
TEST(IsDefaultConstructibleTest, IsTrueOfAnExplicitConstructor) {
  struct Careful {
    explicit Careful() = default;
  };

  EXPECT_TRUE(IsDefaultConstructible<Careful>());
}

/*!
 * Test that a class whose one constructor takes an argument is not made of
 * nothing.
 */
TEST(IsDefaultConstructibleTest, IsFalseOfATypeThatNeedsAnArgument) {
  struct Sized {
    explicit Sized(int /*size*/) {}
  };

  EXPECT_FALSE(IsDefaultConstructible<Sized>());
}

/*!
 * Test that a deleted and a private default constructor, which the caller
 * cannot use, do not count.
 */
TEST(IsDefaultConstructibleTest, IsFalseOfAConstructorOutOfReach) {
  struct Deleted {
    Deleted() = delete;
  };
  class Private {
    Private() = default;
  };

  EXPECT_FALSE(IsDefaultConstructible<Deleted>());
  EXPECT_FALSE(IsDefaultConstructible<Private>());
}

/*!
 * Test that a class that cannot be destroyed, its destructor deleted or
 * private, is not made, as the standard has it.
 */
TEST(IsDefaultConstructibleTest, IsFalseOfADestructorOutOfReach) {
  struct Deleted {
    ~Deleted() = delete;
  };
  class Private {
    ~Private() = default;
  };

  EXPECT_FALSE(IsDefaultConstructible<Deleted>());
  EXPECT_FALSE(IsDefaultConstructible<Private>());
}

/*!
 * Test that a class that is not complete, against the contract, gives false,
 * where the standard leaves the question undefined.
 */
TEST(IsDefaultConstructibleTest, IsFalseOfAnIncompleteClass) {
  EXPECT_FALSE(utl::is_default_constructible<Incomplete>::value);
}

/*!
 * Test that a class with a pure virtual function, of which there is no object,
 * is not made.
 */
TEST(IsDefaultConstructibleTest, IsFalseOfAnAbstractClass) {
  struct Abstract {
    virtual void Do() = 0;

   protected:
    ~Abstract() = default;
  };

  EXPECT_FALSE(IsDefaultConstructible<Abstract>());
}

/*!
 * Test that a reference, which has to refer to something, is not made of
 * nothing, nor is void, though `void()` is an expression.
 */
TEST(IsDefaultConstructibleTest, IsFalseOfAReferenceAndOfVoid) {
  EXPECT_FALSE(IsDefaultConstructible<int&>());
  EXPECT_FALSE(IsDefaultConstructible<void>());
}

/*!
 * Test that an array is not made, as documented, where the standard would ask
 * its element.
 */
TEST(IsDefaultConstructibleTest, IsFalseOfAnArray) {
  // NOLINTNEXTLINE(modernize-avoid-c-arrays): T-20, asked about
  EXPECT_FALSE(utl::is_default_constructible<int[2]>::value);
}

/*!
 * Test that the compiler computes the value, both true and false.
 */
TEST(IsDefaultConstructibleTest, IsAConstantExpression) {
  static_assert(utl::is_default_constructible<int>::value, "a constant");
  static_assert(!utl::is_default_constructible<int&>::value, "a constant");
}

/*!
 * Test that it holds of no trait, as the standard's does.
 */
TEST(ConjunctionTest, IsTrueOfNone) { EXPECT_TRUE(Conjunction<>()); }

/*!
 * Test that it holds where each of three traits holds.
 */
TEST(ConjunctionTest, IsTrueWhereEachHolds) {
  EXPECT_TRUE((Conjunction<Holds, Holds, Holds>()));
}

/*!
 * Test that one trait that fails, the first, one between or the last, is
 * enough.
 */
TEST(ConjunctionTest, IsFalseWhereOneFails) {
  EXPECT_FALSE((Conjunction<Fails, Holds, Holds>()));
  EXPECT_FALSE((Conjunction<Holds, Fails, Holds>()));
  EXPECT_FALSE((Conjunction<Holds, Holds, Fails>()));
}

/*!
 * Test that a trait after one that fails is not looked at: one without a value
 * compiles there.
 */
TEST(ConjunctionTest, StopsAtTheFirstThatFails) {
  EXPECT_FALSE((Conjunction<Holds, Fails, NoTrait>()));
}

/*!
 * Test that the compiler computes the value, both true and false.
 */
TEST(ConjunctionTest, IsAConstantExpression) {
  static_assert(utl::conjunction<Holds, Holds>::value, "a constant");
  static_assert(!utl::conjunction<Holds, Fails>::value, "a constant");
}

}  // namespace
}  // namespace utl_test
