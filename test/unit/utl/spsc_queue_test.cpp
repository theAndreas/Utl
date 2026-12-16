// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// spsc_queue: a queue from one producer to one consumer. On the host these
// tests see its order and its bounds on one thread; SelfCheck in simavr sees
// it between an interrupt and the code it interrupts.

#include <gtest/gtest.h>
#include <utl/index_error.h>
#include <utl/optional.h>
#include <utl/spsc_queue.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <type_traits>

#include "test/support/fixtures/unit/utl/spsc_queue_fixture.h"

namespace utl_test {
namespace {

using utl::IndexError;
using utl::spsc_queue;

using Keys = spsc_queue<uint8_t, 4>;

// Tests the size and the capacity as the compiler sees them: the elements and
// two counts of a byte, for the least capacity, 1, and the largest, 128.
TEST(SpscQueueTest, HoldsItsElementsAndTwoCountsOfAByte) {
  static_assert(sizeof(spsc_queue<uint8_t, 16>) == 18);
  static_assert(Keys::capacity() == 4);
  static_assert(spsc_queue<uint8_t, 1>::capacity() == 1);
  static_assert(spsc_queue<uint8_t, 128>::capacity() == 128);
}

// Tests a copy and an assignment as the compiler sees them: the two sides refer
// to one queue, never to copies.
TEST(SpscQueueTest, IsNeitherCopiedNorAssigned) {
  static_assert(!std::is_copy_constructible_v<Keys>);
  static_assert(!std::is_copy_assignable_v<Keys>);
}

// Tests a queue just made, from which nothing can be read yet.
TEST(SpscQueueTest, IsEmptyWhenMade) {
  Keys const keys;
  EXPECT_TRUE(keys.empty());
  EXPECT_FALSE(keys.full());
  EXPECT_EQ(keys.size(), 0u);
  EXPECT_FALSE(keys.front().HasValue());
}

/*
 * Tests two keys pushed and taken out again, first in, first out:
 * - front() gives the first, and leaves it in;
 * - pop() gives each in turn, and nothing once both are out.
 */
TEST(SpscQueueTest, TakesInTheOrderAdded) {
  Keys keys;
  EXPECT_TRUE(keys.push(1).IsOk());
  EXPECT_TRUE(keys.push(2).IsOk());
  EXPECT_EQ(keys.size(), 2u);
  EXPECT_EQ(*keys.front(), 1);
  EXPECT_EQ(keys.size(), 2u);  // front() leaves it in
  EXPECT_EQ(*keys.pop(), 1);
  EXPECT_EQ(*keys.pop(), 2);
  EXPECT_FALSE(keys.pop().HasValue());
  EXPECT_TRUE(keys.empty());
}

/*
 * Tests nine keys pushed into a queue of four:
 * - the first four go in, the rest are refused, and those in stay as they are;
 * - one popped frees a place, which the next push takes;
 * - the rest come out in order, the one pushed last after them.
 */
TEST(SpscQueueTest, LeavesOutWhatComesWhenFull) {
  Keys keys;
  EXPECT_EQ(PushFrom(keys, 0, 9), 4);
  EXPECT_TRUE(keys.full());
  EXPECT_EQ(keys.push(9), IndexError::kFull);
  EXPECT_EQ(keys.size(), 4u);
  EXPECT_EQ(*keys.pop(), 0);
  EXPECT_FALSE(keys.full());
  EXPECT_TRUE(keys.push(4).IsOk());  // In the place freed
  EXPECT_EQ(PopInOrder(keys, 1), 4);
}

// Tests more keys than a byte counts, through a queue of four, where the size
// must still be right after the counts wrap.
TEST(SpscQueueTest, CountsOnPastTheWrapOfAByte) {
  // 300 through a queue of 4, three at a time: the counts wrap at 256, and
  // their difference still says how many it holds.
  Keys keys;
  int next_in{0};
  int next_out{0};
  bool sizes_right{true};
  while (next_out < 300) {
    next_in = PushFrom(keys, next_in, std::min(next_in + 3, 300));
    sizes_right =
        sizes_right && (keys.size() == static_cast<size_t>(next_in - next_out));
    int const popped{PopInOrder(keys, next_out)};
    ASSERT_EQ(popped, next_in - next_out);
    next_out += popped;
  }
  EXPECT_TRUE(sizes_right);
  EXPECT_TRUE(keys.empty());
}

// Tests the largest capacity, 128, the largest power of two a count of a byte
// holds, filled to its last place.
TEST(SpscQueueTest, FillsAQueueOf128) {
  spsc_queue<uint8_t, 128> bytes;
  EXPECT_EQ(PushFrom(bytes, 0, 200), 128);
  EXPECT_EQ(bytes.size(), 128u);
  EXPECT_TRUE(bytes.full());
  EXPECT_EQ(bytes.push(0), IndexError::kFull);
  EXPECT_EQ(*bytes.pop(), 0);
}

// Tests a queue cleared with two keys in it, which then takes a third as if
// new.
TEST(SpscQueueTest, ClearsWhatItHolds) {
  Keys keys;
  EXPECT_TRUE(keys.push(1).IsOk());
  EXPECT_TRUE(keys.push(2).IsOk());
  keys.clear();
  EXPECT_TRUE(keys.empty());
  EXPECT_TRUE(keys.push(3).IsOk());
  EXPECT_EQ(*keys.pop(), 3);
}

// Tests an element of two members of different widths, as an event a sketch
// passes from an interrupt, which must come out whole.
TEST(SpscQueueTest, CarriesAStruct) {
  struct Event {
    uint8_t kind;
    uint16_t value;
  };

  spsc_queue<Event, 2> events;
  EXPECT_TRUE(events.push(Event{1, 1000}).IsOk());
  utl::optional<Event> const event{events.pop()};
  ASSERT_TRUE(event.HasValue());
  EXPECT_EQ(event->kind, 1);
  EXPECT_EQ(event->value, 1000);
}

}  // namespace
}  // namespace utl_test
