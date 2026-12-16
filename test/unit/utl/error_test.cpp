// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Error: a group and a code, and how it prints.

#include <gtest/gtest.h>
#include <utl/charconv_error.h>
#include <utl/error.h>
#include <utl/error_group.h>
#include <utl/index_error.h>
#include <utl/optional_error.h>
#include <utl/variant_error.h>

#include "test/support/alpha_error.h"
#include "test/support/beta_error.h"
#include "test/support/fixtures/unit/utl/error_fixture.h"

namespace utl_test {
namespace {

/*!
 * Test that an error knows its group and its code, from its entry.
 */
TEST(ErrorTest, HasGroupAndCode) {
  Error const error{AlphaError::kSecond};
  EXPECT_EQ(error.group(), kAlpha);
  EXPECT_EQ(error.code(), 1);
}

/*!
 * Test that the table of a group holds an entry per code, from 0 up to
 * kCount, each with the name of the group.
 */
TEST(ErrorTest, TableHasAnEntryPerCode) {
  EXPECT_EQ(utl::ErrorTable<AlphaError>::kSize, 2u);
  Error const first{kAlphaErrors.entry(AlphaError::kFirst)};
  Error const second{kAlphaErrors.entry(AlphaError::kSecond)};
  EXPECT_EQ(first.group(), kAlpha);
  EXPECT_EQ(first.code(), 0);
  EXPECT_EQ(second.group(), kAlpha);
  EXPECT_EQ(second.code(), 1);
}

/*!
 * Test that the table is made when compiled, as the compiler sees it, so
 * that it can lie in flash.
 */
TEST(ErrorTest, TableIsMadeWhenCompiled) {
  static_assert(kConstantTable.entry(AlphaError::kSecond)->code == 1,
                "the entry of a code holds the code");
  static_assert(
      kConstantTable.entry(AlphaError::kFirst)->group_name == kConstantName,
      "the entry of a code holds the name of the group");
  static_assert(kConstantTable.entry(AlphaError::kCount)->code == 2,
                "kCount has an entry of its own");
}

/*!
 * Test that a code beyond kCount, as one cast from a byte read from a
 * device, gets the entry of kCount rather than whatever lies beyond the
 * table.
 */
TEST(ErrorTest, CodeBeyondCountIsCount) {
  auto const beyond{static_cast<AlphaError>(7)};
  static_assert(kConstantTable.entry(static_cast<AlphaError>(7)) ==
                    kConstantTable.entry(AlphaError::kCount),
                "beyond kCount is kCount, when compiled too");
  Error const error{beyond};
  EXPECT_EQ(error, AlphaError::kCount);
  EXPECT_EQ(Printed(error), "alpha: 2");
}

/*!
 * Test that kCount, though no code, has an entry all the same: an Error of
 * it prints and compares as a code of its group, and reads nothing beyond
 * the table.
 */
TEST(ErrorTest, CountHasAnEntry) {
  Error const count{AlphaError::kCount};
  EXPECT_EQ(count.group(), kAlpha);
  EXPECT_EQ(count.code(), 2);
  EXPECT_EQ(count, AlphaError::kCount);
  EXPECT_NE(count, AlphaError::kSecond);
  EXPECT_EQ(Printed(count), "alpha: 2");
}

/*!
 * Test that an Error of a code equals the Error of its entry in its table.
 */
TEST(ErrorTest, CodeIsItsEntry) {
  EXPECT_EQ(Error{AlphaError::kSecond},
            Error{kAlphaErrors.entry(AlphaError::kSecond)});
  EXPECT_EQ(Error{BetaError::kFirst},
            Error{kBetaErrors.entry(BetaError::kFirst)});
}

/*!
 * Test that two errors are equal only if group and code are, as the codes of
 * two groups may overlap.
 */
TEST(ErrorTest, ComparesGroupAndCode) {
  Error const alpha_first{AlphaError::kFirst};
  EXPECT_EQ(alpha_first, AlphaError::kFirst);
  EXPECT_EQ(AlphaError::kFirst, alpha_first);
  EXPECT_NE(alpha_first, AlphaError::kSecond);
  EXPECT_NE(alpha_first, BetaError::kFirst);
  EXPECT_EQ((Error{kBetaErrors.entry(BetaError::kFirst)}), BetaError::kFirst);
}

/*!
 * Test that an error made in another file is equal, as the group is its
 * address.
 */
TEST(ErrorTest, EqualAcrossTranslationUnits) {
  EXPECT_EQ(MakeAlphaSecondElsewhere(), AlphaError::kSecond);
}

/*!
 * Test that a code of another group can be assigned to an Error, as a code
 * converts to an Error implicitly.
 */
TEST(ErrorTest, IsAssignable) {
  // = rather than braces: what is checked is that a code converts implicitly.
  // NOLINTNEXTLINE(house-braced-var-init): T-3, braces take explicit too
  Error error = AlphaError::kFirst;
  error = BetaError::kFirst;
  EXPECT_EQ(error, BetaError::kFirst);
}

/*!
 * Test that an error of a group whose texts are on says what went wrong.
 */
TEST(ErrorTest, SaysWhatWentWrong) {
  UseAlphaMessages();
  EXPECT_STREQ(
      reinterpret_cast<char const*>(Error{AlphaError::kSecond}.Message()),
      "alpha second");
  EXPECT_EQ(Printed(AlphaError::kFirst), "alpha: alpha first");
}

/*!
 * Test that a code beyond a group's table of texts prints as a code, and has
 * no text.
 */
TEST(ErrorTest, CodeBeyondTheTexts) {
  UseAlphaMessages();
  Error const seventh{&kAlphaUnknownEntry};
  EXPECT_EQ(seventh.group(), kAlpha);
  EXPECT_EQ(Printed(seventh), "alpha: 7");
  EXPECT_STREQ(reinterpret_cast<char const*>(seventh.Message()), "");
}

/*!
 * Test that another array that says "alpha" is another group, as a group is
 * the address of its name, not its words.
 */
TEST(ErrorTest, SameWordsAreAnotherGroup) {
  static char const kOtherAlpha[] = "alpha";
  static utl::ErrorEntry const kOtherFirst{kOtherAlpha, 0};
  EXPECT_NE(ErrorGroup{kOtherAlpha}, kAlpha);
  EXPECT_NE(Error{&kOtherFirst}, AlphaError::kFirst);
}

/*!
 * Test that another entry of the same group and code is another error, as
 * two tables of one group would be, since an error is its entry.
 */
TEST(ErrorTest, OtherEntryIsAnotherError) {
  static utl::ErrorEntry const kAlsoFirst{kAlphaErrorGroup, 0};
  Error const also_first{&kAlsoFirst};
  EXPECT_EQ(also_first.group(), kAlpha);
  EXPECT_EQ(also_first.code(), 0);
  EXPECT_NE(also_first, AlphaError::kFirst);
}

/*!
 * Test that an error of a group whose texts are off prints its code, every
 * digit of it, and has an empty text.
 */
TEST(ErrorTest, PrintsCodeWithoutTexts) {
  EXPECT_STREQ(
      reinterpret_cast<char const*>(Error{BetaError::kFirst}.Message()), "");
  EXPECT_EQ(Printed(BetaError::kFirst), "beta: 0");
  EXPECT_EQ(Printed(Error{kBetaUnknownEntries.data()}), "beta: 10");
  EXPECT_EQ(Printed(Error{&kBetaUnknownEntries[1]}), "beta: 105");
  EXPECT_EQ(Printed(Error{&kBetaUnknownEntries[2]}), "beta: 255");
}

/*!
 * Test that turning the texts on twice keeps one entry, so that the list
 * does not loop.
 */
TEST(ErrorTest, TextsTurnedOnTwice) {
  UseAlphaMessages();
  UseAlphaMessages();
  EXPECT_EQ(Printed(AlphaError::kSecond), "alpha: alpha second");
  EXPECT_EQ(Printed(BetaError::kFirst), "beta: 0");
}

/*!
 * Test that the groups of the library itself say what went wrong, each
 * turned on by a function of its own.
 */
TEST(ErrorTest, LibraryGroupsSayWhatWentWrong) {
  utl::UseIndexMessages();
  utl::UseOptionalMessages();
  utl::UseCharconvMessages();
  utl::UseVariantMessages();
  EXPECT_EQ(Printed(utl::IndexError::kOutOfRange), "index: out of range");
  EXPECT_EQ(Printed(utl::IndexError::kFull), "index: full");
  EXPECT_EQ(Printed(utl::OptionalError::kEmpty), "optional: empty");
  EXPECT_EQ(Printed(utl::CharconvError::kInvalidArgument),
            "charconv: invalid argument");
  EXPECT_EQ(Printed(utl::CharconvError::kOutOfRange), "charconv: out of range");
  EXPECT_EQ(Printed(utl::CharconvError::kValueTooLarge),
            "charconv: value too large");
  EXPECT_EQ(Printed(utl::VariantError::kWrongAlternative),
            "variant: wrong alternative");
}

}  // namespace
}  // namespace utl_test
