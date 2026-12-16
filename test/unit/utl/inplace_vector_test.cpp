// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// inplace_vector: a vector of at most N elements, kept inside.

#include <gtest/gtest.h>
#include <utl/inplace_vector.h>
#include <utl/span.h>
#include <utl/status.h>

#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <utility>
#include <vector>

#include "test/support/fixtures/unit/utl/inplace_vector_fixture.h"

namespace utl_test {
namespace {

/*!
 * Test that the compiler sees the size and the capacity as the elements and
 * a count of 1 byte up to 255 elements, of a size_t from 256 on.
 */
TEST_F(InplaceVectorTest, TakesItsElementsAndACount) {
  static_assert(sizeof(Bytes) == 5);
  static_assert(sizeof(inplace_vector<uint8_t, 255>) == 256);
  static_assert(sizeof(inplace_vector<uint8_t, 256>) == (256 + sizeof(size_t)));
  static_assert((Bytes::capacity() == 4) && (Bytes::max_size() == 4));
}

/*!
 * Test that the compiler sees a vector of either kind of elements as it
 * is: for trivially copyable elements, its bytes are copied, and nothing is
 * destroyed.
 */
TEST_F(InplaceVectorTest, IsTriviallyCopyableWhereItsElementsAre) {
  static_assert(std::is_trivially_copyable_v<Bytes>);
  static_assert(std::is_trivially_destructible_v<Bytes>);
  static_assert(!std::is_trivially_copyable_v<Objects>);
  static_assert(!std::is_trivially_destructible_v<Objects>);
}

/*!
 * Test that a vector the compiler makes is empty.
 */
TEST_F(InplaceVectorTest, IsMadeEmptyWhenCompiled) {
  constexpr Bytes kEmpty;
  static_assert(kEmpty.empty() && kEmpty.size() == 0);  // NOLINT
}

/*!
 * Test that a braced list makes a vector in each way it can.
 *
 * - three values, which it holds in their order
 * - a list after =, which needs the constructor implicit, then assigned
 * - empty braces, which make it empty
 */
TEST_F(InplaceVectorTest, IsMadeOfABracedList) {
  Bytes const bytes{2, 3, 4};
  EXPECT_EQ(bytes.size(), 3u);
  EXPECT_FALSE(bytes.empty());
  EXPECT_EQ(bytes[0], 2);
  EXPECT_EQ(bytes[2], 4);
  // = rather than braces: what is checked is that the constructor of a braced
  // list is implicit.
  // NOLINTNEXTLINE(house-braced-var-init): T-3, braces take explicit too
  Bytes assigned = {9};
  assigned = {5, 6};
  EXPECT_EQ(assigned, (Bytes{5, 6}));
  Bytes const none{};
  EXPECT_TRUE(none.empty());
}

/*!
 * Test that a vector of four is filled by each way to add at the end, until
 * it is full.
 *
 * - push_back() of a temporary and of a const, emplace_back() of one and
 *   none
 * - a fifth, refused by either as kFull, which leaves the four as they were
 */
TEST_F(InplaceVectorTest, AddsAtTheEndUntilFull) {
  Bytes bytes;
  EXPECT_TRUE(bytes.push_back(1).IsOk());
  uint8_t const two{2};
  EXPECT_TRUE(bytes.push_back(two).IsOk());
  EXPECT_TRUE(bytes.emplace_back(uint8_t{3}).IsOk());
  EXPECT_TRUE(bytes.emplace_back().IsOk());  // T(), 0
  EXPECT_EQ(bytes, (Bytes{1, 2, 3, 0}));
  EXPECT_EQ(bytes.push_back(5), IndexError::kFull);
  EXPECT_EQ(bytes.emplace_back(uint8_t{5}), IndexError::kFull);
  EXPECT_EQ(bytes.size(), 4u);  // As it was
}

/*!
 * Test that an element without a default constructor, which the room for
 * the elements needs not have, is made, and leaves the vector trivially
 * copyable.
 */
TEST_F(InplaceVectorTest, MakesAnElementWithoutADefaultConstructor) {
  struct Pin {
    explicit Pin(uint8_t number_in) : number{number_in} {}
    uint8_t number;
  };
  static_assert(std::is_trivially_copyable_v<inplace_vector<Pin, 2>>);

  inplace_vector<Pin, 2> pins;
  EXPECT_TRUE(pins.emplace_back(uint8_t{13}).IsOk());
  EXPECT_TRUE(pins.push_back(Pin{7}).IsOk());
  EXPECT_EQ(pins.front().number, 13);
  EXPECT_EQ(pins.back().number, 7);
}

/*!
 * Test that each way to reach the elements gives them, of a vector and of a
 * const one.
 *
 * - at() of an element added, and of a place in the room not added, which
 *   is out of range
 * - front(), back(), and data() at begin()
 * - [], front() and back() written, and begin() to end() as long as it is
 */
TEST_F(InplaceVectorTest, GivesItsElements) {
  Bytes bytes{2, 3, 4};
  Bytes const& const_bytes{bytes};
  EXPECT_EQ(bytes.at(1).value(), 3);
  EXPECT_EQ(bytes.at(3).status(), IndexError::kOutOfRange);  // Not added
  EXPECT_EQ(bytes.front(), 2);
  EXPECT_EQ(const_bytes.front(), 2);
  EXPECT_EQ(bytes.back(), 4);
  EXPECT_EQ(const_bytes.back(), 4);
  EXPECT_EQ(bytes.data(), bytes.begin());
  EXPECT_EQ(const_bytes.data(), const_bytes.begin());
  bytes[0] = 7;
  bytes.front() = 8;
  bytes.back() = 9;
  EXPECT_EQ(bytes, (Bytes{8, 3, 9}));
  EXPECT_EQ(bytes.end() - bytes.begin(), 3);
  EXPECT_EQ(const_bytes.end() - const_bytes.begin(), 3);
  EXPECT_EQ(bytes.cend() - bytes.cbegin(), 3);
}

/*!
 * Test that a span taken of a vector reads and writes its elements, and
 * that a const vector gives a span that only reads.
 */
TEST_F(InplaceVectorTest, IsASpan) {
  // The sum of the elements a span that only reads gives.
  auto const sum_of{[](utl::span<uint8_t const> values) {
    uint16_t sum{0};
    for (uint8_t const value : values) {
      sum = static_cast<uint16_t>(sum + value);
    }
    return sum;
  }};

  Bytes bytes{2, 3, 4};
  EXPECT_EQ(sum_of(bytes), 9);
  utl::span<uint8_t> const writable{bytes};
  writable[0] = 5;
  EXPECT_EQ(bytes[0], 5);
  Bytes const const_bytes{1};
  EXPECT_EQ(sum_of(const_bytes), 1);
  static_assert(!std::is_convertible_v<Bytes const&, utl::span<uint8_t>>);
}

/*!
 * Test that an insert in the middle and at the front puts the element
 * before the position, until the vector is full.
 *
 * - each moves the elements after it back by one
 * - one more is refused as kFull
 * - emplace() at end(), after one is removed, adds there
 */
TEST_F(InplaceVectorTest, InsertsBeforeAPosition) {
  Bytes bytes{2, 4};
  EXPECT_TRUE(bytes.insert(bytes.begin() + 1, 3).IsOk());
  uint8_t const one{1};
  EXPECT_TRUE(bytes.insert(bytes.begin(), one).IsOk());
  EXPECT_EQ(bytes, (Bytes{1, 2, 3, 4}));
  EXPECT_EQ(bytes.insert(bytes.begin(), 0), IndexError::kFull);
  bytes.pop_back();
  EXPECT_TRUE(bytes.emplace(bytes.end(), uint8_t{5}).IsOk());  // At the end
  EXPECT_EQ(bytes, (Bytes{1, 2, 3, 5}));
}

/*!
 * Test that an insert at a position past the elements yet within the room,
 * where it would leave a gap, is refused.
 */
TEST_F(InplaceVectorTest, InsertsNowhereOutside) {
  Bytes bytes{2, 3};
  // Within the room, past the elements.
  EXPECT_EQ(bytes.insert(bytes.end() + 1, 0), IndexError::kOutOfRange);
  EXPECT_EQ(bytes, (Bytes{2, 3}));
}

/*!
 * Test that an insert of the vector's own last element, which the others
 * move over while they make room, takes its value first.
 */
TEST_F(InplaceVectorTest, InsertsAnElementOfItself) {
  Objects objects{1, 2, 3};
  // The last, which moves while the others make room.
  EXPECT_TRUE(objects.insert(objects.begin(), objects.back()).IsOk());
  EXPECT_EQ(Values(objects), (std::vector<int>{3, 1, 2, 3}));
}

/*!
 * Test that erase() of one, of a range, of an empty range and of the last
 * moves the rest back.
 *
 * - each returns the position after what it erased
 * - the elements after it move back to close the gap
 */
TEST_F(InplaceVectorTest, ErasesAndMovesTheRestBack) {
  Bytes bytes{1, 2, 3, 4};
  uint8_t const* const next{bytes.erase(bytes.begin() + 1)};
  EXPECT_EQ(*next, 3);
  EXPECT_EQ(bytes, (Bytes{1, 3, 4}));
  EXPECT_EQ(bytes.erase(bytes.begin(), bytes.begin() + 2), bytes.begin());
  EXPECT_EQ(bytes, (Bytes{4}));
  EXPECT_EQ(bytes.erase(bytes.begin(), bytes.begin()), bytes.begin());
  uint8_t const* const after_last{bytes.erase(bytes.begin())};  // The last
  EXPECT_EQ(after_last, bytes.end());
  EXPECT_TRUE(bytes.empty());
}

/*!
 * Test that pop_back() removes the last element, then clear() the rest.
 */
TEST_F(InplaceVectorTest, RemovesFromTheEnd) {
  Bytes bytes{1, 2, 3};
  bytes.pop_back();
  EXPECT_EQ(bytes, (Bytes{1, 2}));
  bytes.clear();
  EXPECT_TRUE(bytes.empty());
}

/*!
 * Test that resize() changes the size down, up, and up with a value, but
 * not beyond the capacity.
 *
 * - down drops the elements at the end
 * - up adds T(), 0, or the value given
 * - beyond is refused as kFull, in either form, and changes nothing
 */
TEST_F(InplaceVectorTest, Resizes) {
  Bytes bytes{1, 2, 3};
  EXPECT_TRUE(bytes.resize(1).IsOk());
  EXPECT_EQ(bytes, (Bytes{1}));
  EXPECT_TRUE(bytes.resize(3).IsOk());
  EXPECT_EQ(bytes, (Bytes{1, 0, 0}));
  EXPECT_TRUE(bytes.resize(4, 9).IsOk());
  EXPECT_EQ(bytes, (Bytes{1, 0, 0, 9}));
  EXPECT_EQ(bytes.resize(5), IndexError::kFull);
  EXPECT_EQ(bytes.resize(5, 1), IndexError::kFull);
  EXPECT_EQ(bytes.size(), 4u);  // As it was
}

/*!
 * Test that vectors of the same elements compare equal, and those of one
 * element that differs or of one element fewer unequal.
 */
TEST_F(InplaceVectorTest, Compares) {
  EXPECT_EQ((Bytes{1, 2}), (Bytes{1, 2}));
  EXPECT_NE((Bytes{1, 2}), (Bytes{1, 3}));
  EXPECT_NE((Bytes{1, 2}), (Bytes{1}));
  EXPECT_FALSE((Bytes{1, 2}) != (Bytes{1, 2}));
}

/*!
 * Test that elements that count how many of them live are made and
 * destroyed through each operation that makes or removes one, so that none
 * is left over or destroyed twice.
 */
TEST_F(InplaceVectorTest, MakesAndDestroysEachElementOnce) {
  {
    Objects objects{1, 2};
    EXPECT_EQ(CountedElement::alive, 2);
    EXPECT_TRUE(objects.push_back(CountedElement{3}).IsOk());
    EXPECT_EQ(CountedElement::alive, 3);
    objects.pop_back();
    EXPECT_EQ(CountedElement::alive, 2);
    EXPECT_TRUE(objects.resize(4, CountedElement{7}).IsOk());
    EXPECT_EQ(Values(objects), (std::vector<int>{1, 2, 7, 7}));
    objects.erase(objects.begin(), objects.begin() + 2);
    EXPECT_EQ(Values(objects), (std::vector<int>{7, 7}));
    EXPECT_EQ(CountedElement::alive, 2);
    EXPECT_TRUE(objects.insert(objects.begin() + 1, CountedElement{5}).IsOk());
    EXPECT_EQ(Values(objects), (std::vector<int>{7, 5, 7}));
    EXPECT_EQ(CountedElement::alive, 3);
    EXPECT_TRUE(objects.emplace(objects.end(), 6).IsOk());
    EXPECT_EQ(Values(objects), (std::vector<int>{7, 5, 7, 6}));
    EXPECT_NE(objects, (Objects{7, 5, 7, 8}));
    objects = {4};
    EXPECT_EQ(CountedElement::alive, 1);
  }
  EXPECT_EQ(CountedElement::alive, 0);
}

/*!
 * Test that elements that are not trivially copyable are copied and moved
 * one by one.
 *
 * - a copy and a move make each element anew
 * - an assignment of another, of a temporary, and of itself, copied or
 *   moved, leaves the values assigned
 */
TEST_F(InplaceVectorTest, CopiesAndMovesElementByElement) {
  Objects const original{1, 2};
  Objects copy{original};
  EXPECT_EQ(copy, original);
  EXPECT_EQ(CountedElement::alive, 4);
  Objects const moved{std::move(copy)};
  EXPECT_EQ(Values(moved), (std::vector<int>{1, 2}));

  Objects assigned{9, 9, 9};
  assigned = original;
  EXPECT_EQ(assigned, original);
  assigned = Objects{5};
  EXPECT_EQ(Values(assigned), (std::vector<int>{5}));
  Objects const& same{assigned};
  assigned = same;  // To itself
  EXPECT_EQ(Values(assigned), (std::vector<int>{5}));
  Objects& alias{assigned};
  assigned = std::move(alias);  // To itself, which keeps it
  EXPECT_EQ(Values(assigned), (std::vector<int>{5}));
}

/*!
 * Test that bytes are copied and assigned as a whole, as the bytes they
 * are, and still give the same elements.
 */
TEST_F(InplaceVectorTest, CopiesTriviallyCopyableElementsAsBytes) {
  Bytes const original{1, 2};
  Bytes copy{original};
  EXPECT_EQ(copy, original);
  copy = Bytes{3};
  EXPECT_EQ(copy, (Bytes{3}));
}

/*!
 * Test that an element of a temporary is given as a value moved out of it,
 * so that no reference to it outlives the vector.
 */
TEST_F(InplaceVectorTest, GivesAnElementOfATemporaryMovedOut) {
  static_assert(
      std::is_same_v<decltype(inplace_vector<CountedElement, 4>{1, 2}[0]),
                     CountedElement>);
  static_assert(
      std::is_same_v<decltype(Objects{1, 2}.front()), CountedElement>);
  static_assert(std::is_same_v<decltype(Objects{1, 2}.back()), CountedElement>);

  EXPECT_EQ((inplace_vector<CountedElement, 4>{1, 2, 3}[1].value), 2);
  EXPECT_EQ((Objects{1, 2, 3}.front().value), 1);
  EXPECT_EQ((Objects{1, 2, 3}.back().value), 3);
}

/*!
 * Test that the compiler sees the vector's own moves not throw where the
 * moves of its elements do not.
 */
TEST_F(InplaceVectorTest, MovesWithoutThrowing) {
  static_assert(std::is_nothrow_move_constructible_v<Objects>);
  static_assert(std::is_nothrow_move_assignable_v<Objects>);
}

}  // namespace
}  // namespace utl_test
