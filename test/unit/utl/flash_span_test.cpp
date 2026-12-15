// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// flash_span: a view of elements in flash. On the host flash is RAM, so these
// tests see what it gives, not that it reads flash; SelfCheck in simavr does.

#include <avr/pgmspace.h>
#include <gtest/gtest.h>
#include <utl/array.h>
#include <utl/flash_span.h>
#include <utl/index_error.h>
#include <utl/status.h>

#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <vector>

#include "test/support/fixtures/unit/utl/flash_span_fixture.h"

namespace utl_test {
namespace {

using utl::flash_span;
using utl::IndexError;

// Tests where the compiler sees it that a view is a pointer and a size, and
// copied as they are.
TEST(FlashSpanTest, IsAPointerAndASize) {
  static_assert(sizeof(flash_span<uint8_t>) ==
                (sizeof(void*) + sizeof(size_t)));
  static_assert(std::is_trivially_copyable_v<flash_span<Color>>);
}

// Tests where the compiler sees it that a view is made of an array only
// explicitly, as its type does not tell where it lies.
TEST(FlashSpanTest, IsMadeOfAnArrayOnlyExplicitly) {
  using Rows = uint8_t const(&)[4];  // NOLINT(modernize-avoid-c-arrays)
  static_assert(!std::is_convertible_v<Rows, flash_span<uint8_t>>);
  static_assert(std::is_constructible_v<flash_span<uint8_t>, Rows>);
  static_assert(!std::is_convertible_v<utl::array<uint8_t, 3> const&,
                                       flash_span<uint8_t>>);
  // Of the elements' own type only.
  static_assert(!std::is_constructible_v<flash_span<uint16_t>, Rows>);
}

// Tests the size in elements and in bytes, of elements of one byte and of two,
// where the compiler computes it.
TEST(FlashSpanTest, GivesItsSizeAtCompileTime) {
  constexpr flash_span<uint8_t> kRowsSpan{kRows};
  static_assert((kRowsSpan.size() == 4) && (kRowsSpan.size_bytes() == 4));
  static_assert(flash_span<uint16_t>{kSteps}.size_bytes() == 6);
}

// NOLINTNEXTLINE(modernize-avoid-c-arrays)
constexpr int32_t kOffsets[] PROGMEM{-70000, 70000};

// Tests an element of each width that is read apart, and one without a
// default constructor, which reading it must not need.
TEST(FlashSpanTest, ReadsEachWidth) {
  flash_span<uint8_t> const rows{kRows};
  flash_span<uint16_t> const steps{kSteps};
  flash_span<int32_t> const offsets{kOffsets};
  flash_span<Color> const colors{kColors};
  EXPECT_EQ(rows[2], 0xa5);
  EXPECT_EQ(steps[1], 200);
  EXPECT_EQ(offsets[0], -70000);
  EXPECT_EQ(colors[1].blue, 255);
  EXPECT_EQ(flash_span<PinNumber>{kPins}[1].number, 13);
}

// Two bytes, trivially copyable but not trivial, with private members: GCC's
// -Wclass-memaccess refuses either in a memcpy to its type.
class Option {
 public:
  enum class Kind : uint8_t { kFlag, kNumber };
  constexpr Option(char name, Kind kind) : name_{name}, kind_{kind} {}
  [[nodiscard]] char GetName() const { return name_; }
  [[nodiscard]] Kind GetKind() const { return kind_; }

 private:
  char name_;
  Kind kind_;
};

// NOLINTNEXTLINE(modernize-avoid-c-arrays)
constexpr Option kOptions[] PROGMEM{Option{'a', Option::Kind::kFlag},
                                    Option{'b', Option::Kind::kNumber}};

// Tests an element that is no aggregate, read whole and seen through its
// getters.
TEST(FlashSpanTest, ReadsAClassWithPrivateMembers) {
  Option const option{flash_span<Option>{kOptions}[1]};
  EXPECT_EQ(option.GetName(), 'b');
  EXPECT_EQ(option.GetKind(), Option::Kind::kNumber);
}

// Tests each element read in turn, of two widths, and a view of none, through
// which the loop does not run.
TEST(FlashSpanTest, GoesThroughARangeBasedFor) {
  EXPECT_EQ(ReadAll(flash_span<uint8_t>{kRows}),
            (std::vector<uint8_t>{0x3c, 0x42, 0xa5, 0x81}));
  EXPECT_EQ(ReadAll(flash_span<uint16_t>{kSteps}),
            (std::vector<uint16_t>{100, 200, 400}));
  EXPECT_TRUE(ReadAll(flash_span<uint8_t>{}).empty());
}

constexpr utl::array<uint8_t, 3> kArray PROGMEM{{7, 8, 9}};

// Tests a utl::array in flash, a pointer into an array and a size, which view
// a part of it, and the default, which views nothing.
TEST(FlashSpanTest, IsMadeOfAnArrayOrAPointerAndASize) {
  flash_span<uint8_t> const of_array{kArray};
  EXPECT_EQ(ReadAll(of_array), (std::vector<uint8_t>{7, 8, 9}));
  flash_span<uint8_t> const of_pointer{kRows + 1, 2};
  EXPECT_EQ(ReadAll(of_pointer), (std::vector<uint8_t>{0x42, 0xa5}));
  EXPECT_EQ(of_pointer.data(), kRows + 1);
  flash_span<uint8_t> const none;
  EXPECT_TRUE(none.empty());
  EXPECT_EQ(none.data(), nullptr);
}

constexpr utl::array<uint8_t, 0> kNoArray PROGMEM{};

// Tests a utl::array of size 0 in flash, which has no element to point at.
TEST(FlashSpanTest, IsMadeOfAnArrayOfNoElements) {
  flash_span<uint8_t> const none{kNoArray};

  EXPECT_TRUE(none.empty());
  EXPECT_TRUE(ReadAll(none).empty());
}

// Tests the first, the last and a checked element, and a checked one at the
// end of the view, which is an error.
TEST(FlashSpanTest, GivesItsElements) {
  flash_span<uint16_t> const steps{kSteps};
  EXPECT_FALSE(steps.empty());
  EXPECT_EQ(steps.front(), 100);
  EXPECT_EQ(steps.back(), 400);
  EXPECT_EQ(steps.at(2).value(), 400);
  EXPECT_EQ(steps.at(3).status(), IndexError::kOutOfRange);
}

// Read() and the checked at() copy an element into an object the caller has,
// rather than return it.
TEST(FlashSpanTest, ReadsAnElementIntoAnObject) {
  flash_span<Color> const colors{kColors};
  Color color{1, 2, 3};

  colors.Read(1, color);

  EXPECT_TRUE((color.red == 0) && (color.green == 128) && (color.blue == 255))
      << "Read() copies the element into the object";
}

// Tests an element without a default constructor, into an object the caller
// made with a value of its own.
TEST(FlashSpanTest, ReadsIntoAnObjectWithoutADefaultConstructor) {
  PinNumber pin{0};

  flash_span<PinNumber>{kPins}.Read(1, pin);

  EXPECT_EQ(pin.number, 13) << "Read() needs no default constructor";
}

// Tests the checked at() into an object, at the last index within the view.
TEST(FlashSpanTest, ReadsAnElementIntoAnObjectChecked) {
  flash_span<uint16_t> const steps{kSteps};
  uint16_t step{0};

  utl::Status const status{steps.at(2, step)};

  EXPECT_TRUE(status.IsOk() && (step == 400))
      << "at() copies the element at an index within the view";
}

// Tests the checked at() into an object at the end of the view, the first
// index beyond it.
TEST(FlashSpanTest, LeavesTheObjectBeyondTheEnd) {
  flash_span<uint16_t> const steps{kSteps};
  uint16_t step{7};

  utl::Status const status{steps.at(3, step)};

  EXPECT_TRUE((status == IndexError::kOutOfRange) && (step == 7))
      << "at() leaves the object as it was beyond the end";
}

// Tests each part within the view, an empty one at its end, and each that
// reaches past it, by a count so large that offset + count overflows too.
TEST(FlashSpanTest, TakesAPart) {
  flash_span<uint8_t> const rows{kRows};
  EXPECT_EQ(ReadAll(rows.first(2).value()), (std::vector<uint8_t>{0x3c, 0x42}));
  EXPECT_EQ(ReadAll(rows.last(1).value()), (std::vector<uint8_t>{0x81}));
  EXPECT_EQ(ReadAll(rows.subspan(3).value()), (std::vector<uint8_t>{0x81}));
  EXPECT_TRUE(rows.subspan(4).value().empty());
  EXPECT_EQ(ReadAll(rows.subspan(1, 2).value()),
            (std::vector<uint8_t>{0x42, 0xa5}));
  EXPECT_EQ(rows.first(5).status(), IndexError::kOutOfRange);
  EXPECT_EQ(rows.last(5).status(), IndexError::kOutOfRange);
  EXPECT_EQ(rows.subspan(5).status(), IndexError::kOutOfRange);
  EXPECT_EQ(rows.subspan(5, 0).status(), IndexError::kOutOfRange);
  EXPECT_EQ(rows.subspan(2, 3).status(), IndexError::kOutOfRange);
  // Without an overflow of offset + count.
  EXPECT_EQ(rows.subspan(1, static_cast<size_t>(-1)).status(),
            IndexError::kOutOfRange);
}

// Tests an iterator at the start, and moved on by one, against the start and
// the end.
TEST(FlashSpanTest, ComparesIterators) {
  flash_span<uint8_t> const rows{kRows};
  auto position{rows.begin()};
  EXPECT_TRUE(position == rows.begin());
  EXPECT_TRUE(position != rows.end());
  ++position;
  EXPECT_EQ(*position, 0x42);
  EXPECT_FALSE(position == rows.begin());
}

}  // namespace
}  // namespace utl_test
