// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the tests of test/unit/utl/spsc_queue_test.cpp share.

#ifndef UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_SPSC_QUEUE_FIXTURE_H_
#define UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_SPSC_QUEUE_FIXTURE_H_

#include <utl/index_error.h>
#include <utl/optional.h>
#include <utl/spsc_queue.h>

#include <cstddef>
#include <cstdint>

namespace utl_test {

using utl::IndexError;
using utl::spsc_queue;

using Keys = spsc_queue<uint8_t, 4>;

// Pushes `first` on, one by one, while the queue takes them; returns the next
// one not pushed.
template <size_t N>
int PushFrom(utl::spsc_queue<uint8_t, N>& queue, int first, int last) {
  int next{first};
  while ((next < last) && queue.push(static_cast<uint8_t>(next)).IsOk()) {
    ++next;
  }
  return next;
}

// Pops each, and returns how many came in order from `first` on.
template <size_t N>
int PopInOrder(utl::spsc_queue<uint8_t, N>& queue, int first) {
  int next{first};
  while (utl::optional<uint8_t> const value{queue.pop()}) {
    if (*value != static_cast<uint8_t>(next)) {
      break;
    }
    ++next;
  }
  return next - first;
}

}  // namespace utl_test

#endif  // UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_SPSC_QUEUE_FIXTURE_H_
