// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

#include "utl/xorshift32.h"

#include <stdint.h>

#include "utl/bit.h"

namespace utl {
namespace {

using Word = Bit<uint32_t>;

// The shifts of the triple (13, 17, 5) of Marsaglia's paper, one of those
// that give the longest period.
constexpr uint8_t kFirstShift{13u};
constexpr uint8_t kSecondShift{17u};
constexpr uint8_t kThirdShift{5u};

}  // namespace

uint32_t Xorshift32::operator()() {
  uint32_t const first{
      Word::ToggleBitGroup(state_, Word::ShiftUp(state_, kFirstShift))};
  uint32_t const second{
      Word::ToggleBitGroup(first, Word::ShiftDown(first, kSecondShift))};
  state_ = Word::ToggleBitGroup(second, Word::ShiftUp(second, kThirdShift));
  return state_;
}

uint32_t Xorshift32::Below(uint32_t bound) {
  uint32_t const next{(*this)()};
  return (bound == 0u) ? 0u : (next % bound);
}

}  // namespace utl
