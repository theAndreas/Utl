// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

#include "utl/utf8.h"

#include <stddef.h>
#include <stdint.h>

#include "utl/bit.h"
#include "utl/flash_string_view.h"
#include "utl/string_view.h"

namespace utl {
namespace {

using Byte = Bit<uint8_t>;
using Word = Bit<uint32_t>;

/*
 * What the first byte of a sequence says: how many bytes follow it, the mask
 * of the bits of the code point it holds, and the least code point a sequence
 * of its length may hold, as a smaller one is an overlong form.
 */
struct Lead {
  uint8_t continuations;
  uint8_t bits;
  uint32_t minimum;
};

// A form of lead byte: the bits that tell it, which the mask keeps, and what
// Lead says of it.
struct LeadForm {
  uint8_t mask;
  uint8_t tag;
  Lead lead;
};

constexpr LeadForm kOneByte{0x80u, 0x00u, {0u, 0x7Fu, 0x00u}};
constexpr LeadForm kTwoBytes{0xE0u, 0xC0u, {1u, 0x1Fu, 0x80u}};
constexpr LeadForm kThreeBytes{0xF0u, 0xE0u, {2u, 0x0Fu, 0x800u}};
constexpr LeadForm kFourBytes{0xF8u, 0xF0u, {3u, 0x07u, 0x10000u}};

constexpr uint8_t kContinuationMask{0xC0u};
constexpr uint8_t kContinuationTag{0x80u};
constexpr uint8_t kContinuationBits{0x3Fu};
constexpr uint8_t kBitsPerContinuation{6u};

constexpr uint32_t kFirstSurrogate{0xD800u};
constexpr uint32_t kLastSurrogate{0xDFFFu};
constexpr uint32_t kLastCodePoint{0x10FFFFu};

constexpr bool IsForm(uint8_t byte, LeadForm const& form) {
  return Byte::ReadBitGroup(byte, form.mask) == form.tag;
}

// What the lead byte `byte` of `form` says.
constexpr Lead ReadForm(uint8_t byte, LeadForm const& form) {
  return Lead{form.lead.continuations, Byte::ReadBitGroup(byte, form.lead.bits),
              form.lead.minimum};
}

// Reads the lead byte `byte` into `lead`, its bits masked; false for a byte
// that leads no sequence, a continuation or one of 0xF8 on.
bool ReadLead(uint8_t byte, Lead& lead) {
  bool found{true};
  if (IsForm(byte, kOneByte)) {
    lead = ReadForm(byte, kOneByte);
  } else if (IsForm(byte, kTwoBytes)) {
    lead = ReadForm(byte, kTwoBytes);
  } else if (IsForm(byte, kThreeBytes)) {
    lead = ReadForm(byte, kThreeBytes);
  } else if (IsForm(byte, kFourBytes)) {
    lead = ReadForm(byte, kFourBytes);
  } else {
    found = false;
  }
  return found;
}

constexpr bool IsContinuation(uint8_t byte) {
  return Byte::ReadBitGroup(byte, kContinuationMask) == kContinuationTag;
}

// Whether `code_point` is one UTF-8 may encode: no surrogate, none beyond
// U+10FFFF.
bool IsScalarValue(uint32_t code_point) {
  bool const is_surrogate{(code_point >= kFirstSurrogate) &&
                          (code_point <= kLastSurrogate)};
  return !is_surrogate && (code_point <= kLastCodePoint);
}

// `Text` is a view of chars in flash or in RAM: both read a char by [].
template <typename Text>
uint8_t ReadByte(Text text, size_t position) {
  return static_cast<uint8_t>(text[position]);
}

template <typename Text>
uint32_t Decode(Text text, size_t& position) {
  size_t const start{position};
  Lead lead{};
  bool const is_lead{ReadLead(ReadByte(text, start), lead)};
  size_t const end{start + 1u + lead.continuations};
  if (!is_lead || (end > text.size())) {
    position = start + 1u;
    return kReplacementCharacter;
  }

  bool continued{true};
  uint32_t code_point{lead.bits};
  for (size_t index{start + 1u}; index < end; index++) {
    uint8_t const byte{ReadByte(text, index)};
    continued = continued && IsContinuation(byte);
    uint32_t const bits{Byte::ReadBitGroup(byte, kContinuationBits)};
    uint32_t const shifted{Word::ShiftUp(code_point, kBitsPerContinuation)};
    code_point = Word::Combine(shifted, bits);
  }

  bool const is_shortest{code_point >= lead.minimum};
  if (!continued || !is_shortest || !IsScalarValue(code_point)) {
    position = start + 1u;
    return kReplacementCharacter;
  }
  position = end;
  return code_point;
}

}  // namespace

uint32_t DecodeUtf8(flash_string_view text, size_t& position) {
  return Decode(text, position);
}

uint32_t DecodeUtf8(string_view text, size_t& position) {
  return Decode(text, position);
}

}  // namespace utl
