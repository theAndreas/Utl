// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*!
 * \file
 * \brief std::bitset, which avr-gcc lacks, kept in bytes, with test() returning
 *        a Result.
 */

#ifndef UTL_SRC_UTL_BITSET_H_
#define UTL_SRC_UTL_BITSET_H_

#include <stddef.h>
#include <stdint.h>

#include "utl/all_any_of.h"
#include "utl/array.h"
#include "utl/bit.h"
#include "utl/index_error.h"
#include "utl/internal/type_traits.h"
#include "utl/misuse.h"
#include "utl/result.h"

namespace utl {

/*!
 * \brief A row of N bits, each read and written by its position, kept in as few
 *        bytes as hold them.
 *
 * For a set of flags that outgrows an integer, as one bit for each of a
 * number of animations that grows:
 *
 * \code{.cpp}
 * constexpr size_t kAnimations{40};
 * constexpr utl::bitset<kAnimations> kAllButNone{~utl::bitset<kAnimations>{1}};
 *
 * utl::bitset<kAnimations> favourites{kAllButNone};
 * favourites[7] = false;
 * favourites.count();  // 38
 * favourites.test(kAnimations).ValueOr(false);  // false, as 40 lies beyond
 * \endcode
 *
 * The bit at position `n` lies in byte `n / 8`, at bit `n % 8`, so that the
 * AVR reads and writes it as a byte, never as an integer of 32 bits or more.
 * It takes (N + 7) / 8 bytes and nothing else, needs no alignment, and is
 * trivially copyable: a struct that holds it gets no padding for it, and is
 * stored and compared byte by byte. The bits beyond N in the last byte stay
 * cleared.
 *
 * \tparam N The number of bits, at least 1.
 *
 * \stddiff test() returns a Result with IndexError::kOutOfRange where
 *          std::bitset::test() throws, as a sketch is built without exceptions,
 *          and set() and reset() of a position beyond N are undefined where the
 *          standard's throw. The constructor of an integer is explicit, and
 *          takes a `uint64_t`, as wide as the standard's `unsigned long long`.
 *          The operators of two bitsets but `==` and `!=`, the shifts, flip(),
 *          and the conversions to an integer and to text are not there.
 */
template <size_t N>
class bitset {
  static_assert(N > 0u, "bitset: N is at least 1");

 public:
  /*!
   * \brief A bit of a bitset, as operator[] gives it for writing: it reads as a
   *        `bool`, and assigning a `bool` or another bit writes through.
   */
  using reference = Bit<uint8_t>::Reference;

  /*! \brief Makes a bitset with every bit cleared. */
  constexpr bitset() = default;

  /*!
   * \brief Makes a bitset of the bits of `value`, its bit 0 at position 0.
   *
   * Bits of `value` at N and above are dropped; positions at 64 and above,
   * which `value` does not reach, are cleared. Meant for a constant, which
   * the compiler makes: made at run time, it shifts an integer of 64 bits,
   * which the AVR does by a call into its library.
   *
   * \param[in] value The bits to start with.
   */
  constexpr explicit bitset(uint64_t value)
      : bitset{value, internal::MakeIndexSequence<kByteCount>{}} {}

  /*! \brief Returns the number of bits, N. */
  constexpr size_t size() const { return N; }

  /*!
   * \brief Returns whether the bit at `position` is set, unchecked.
   *
   * \param[in] position The position, from 0.
   * \pre `position` < N. Beyond it the access is undefined; with
   *      `UTL_CHECK_ACCESS` at 1 it is reported first, as Misuse::kIndex.
   */
  constexpr bool operator[](size_t position) const& {
    return static_cast<void>(internal::Check(position < N, Misuse::kIndex)),
           Bit<uint8_t>::ReadBit(ByteOf(position), BitOf(position));
  }

  /*!
   * \brief Returns the bit at `position` for writing, unchecked: assigning a
   *        `bool` to it sets or clears that bit.
   *
   * \param[in] position The position, from 0.
   * \return The bit, which reads as a `bool` and writes through to the bitset.
   * \pre `position` < N, as for the other.
   */
  reference operator[](size_t position) & {
    return static_cast<void>(internal::Check(position < N, Misuse::kIndex)),
           reference{ByteOf(position), BitOf(position)};
  }

  /*!
   * \brief Returns whether the bit at `position` of a temporary bitset is set,
   *        as a reference into it would dangle.
   *
   * \param[in] position The position, from 0.
   * \pre `position` < N, as for the others.
   */
  bool operator[](size_t position) && {
    return static_cast<bitset const&>(*this)[position];
  }

  /*!
   * \brief Returns whether the bit at `position` is set, or
   *        IndexError::kOutOfRange.
   *
   * \param[in] position The position, from 0.
   * \return Whether the bit is set, or IndexError::kOutOfRange if `position` >=
   *         N.
   *
   * \stddiff Returns a Result where std::bitset::test() throws
   *          std::out_of_range.
   */
  Result<bool> test(size_t position) const {
    if (position >= N) {
      return IndexError::kOutOfRange;
    }
    return (*this)[position];
  }

  /*! \brief Returns whether every bit is set. */
  bool all() const { return count() == N; }

  /*! \brief Returns whether a bit is set. */
  bool any() const {
    return any_of(bytes_.begin(), bytes_.end(),
                  [](uint8_t byte) { return byte != 0u; });
  }

  /*! \brief Returns whether no bit is set. */
  bool none() const { return !any(); }

  /*! \brief Returns the number of bits that are set. */
  size_t count() const {
    size_t bits{0u};
    for (uint8_t const byte : bytes_) {
      bits += CountOf(byte);
    }
    return bits;
  }

  /*!
   * \brief Sets every bit.
   *
   * \return This bitset.
   */
  bitset& set() & {
    *this = ~bitset{};
    return *this;
  }

  /*! \brief Deleted: of a temporary bitset, the reference would dangle. */
  bitset& set() && = delete;

  /*!
   * \brief Sets the bit at `position` to `value`, unchecked.
   *
   * \param[in] position The position, from 0.
   * \param[in] value True to set the bit, false to clear it.
   * \return This bitset.
   * \pre `position` < N, as for operator[].
   */
  bitset& set(size_t position, bool value = true) & {
    (*this)[position] = value;
    return *this;
  }

  /*! \brief Deleted: of a temporary bitset, the reference would dangle. */
  bitset& set(size_t position, bool value = true) && = delete;

  /*!
   * \brief Clears every bit.
   *
   * \return This bitset.
   */
  bitset& reset() & {
    bytes_.fill(0u);
    return *this;
  }

  /*! \brief Deleted: of a temporary bitset, the reference would dangle. */
  bitset& reset() && = delete;

  /*!
   * \brief Clears the bit at `position`, unchecked.
   *
   * \param[in] position The position, from 0.
   * \return This bitset.
   * \pre `position` < N, as for operator[].
   */
  bitset& reset(size_t position) & { return set(position, false); }

  /*! \brief Deleted: of a temporary bitset, the reference would dangle. */
  bitset& reset(size_t position) && = delete;

  /*!
   * \brief Returns a copy with every bit turned: a set one cleared, a cleared
   *        one set.
   *
   * `constexpr`, so that a constant of all bits but some is written in C++11,
   * where set() and reset() cannot be: `~bitset<N>{1}` is every bit but bit 0.
   */
  constexpr bitset operator~() const {
    return bitset{*this, internal::MakeIndexSequence<kByteCount>{}};
  }

  /*!
   * \brief Returns whether `a` and `b` have the same bits set.
   *
   * \param[in] a A bitset.
   * \param[in] b Another of the same size.
   */
  friend bool operator==(bitset const& a, bitset const& b) {
    return a.bytes_ == b.bytes_;
  }

  /*!
   * \brief Returns whether `a` and `b` differ in a bit.
   *
   * \param[in] a A bitset.
   * \param[in] b Another of the same size.
   */
  friend bool operator!=(bitset const& a, bitset const& b) { return !(a == b); }

 private:
  static constexpr size_t kBitsPerByte{8u};
  static constexpr size_t kByteCount{(N + kBitsPerByte - 1u) / kBitsPerByte};
  static constexpr uint8_t kFullByte{0xFFu};
  static constexpr size_t kBitsInLastByte{N -
                                          ((kByteCount - 1u) * kBitsPerByte)};
  // The bits of the last byte that lie below N; those above stay cleared, so
  // that count() and == need not mask them.
  static constexpr uint8_t kLastByteMask{Bit<uint8_t>::Invert(
      Bit<uint8_t>::ShiftUp(kFullByte, static_cast<uint8_t>(kBitsInLastByte)))};
  // The width of the integer the constructor takes, in bytes: a byte beyond it
  // is cleared, as a shift by as much would be undefined.
  static constexpr size_t kValueBytes{sizeof(uint64_t)};

  using Bytes = array<uint8_t, kByteCount>;

  // Of an integer: byte `Indices` of `value` each, the last one masked.
  template <size_t... Indices>
  constexpr bitset(uint64_t value,
                   internal::IndexSequence<Indices...> /*indices*/)
      : bytes_{{Masked(ByteOfValue(value, Indices), Indices)...}} {}

  // Of `other` turned, byte by byte, the last one masked.
  template <size_t... Indices>
  constexpr bitset(bitset const& other,
                   internal::IndexSequence<Indices...> /*indices*/)
      : bytes_{
            {Masked(Bit<uint8_t>::Invert(other.bytes_[Indices]), Indices)...}} {
  }

  static constexpr uint8_t ByteOfValue(uint64_t value, size_t index) {
    return (index < kValueBytes)
               ? static_cast<uint8_t>(Bit<uint64_t>::ReadBitGroup(
                     value, kFullByte,
                     static_cast<uint8_t>(index * kBitsPerByte)))
               : uint8_t{0u};
  }

  // `byte` with the bits beyond N cleared where it is the last.
  static constexpr uint8_t Masked(uint8_t byte, size_t index) {
    return (index == (kByteCount - 1u))
               ? Bit<uint8_t>::ReadBitGroup(byte, kLastByteMask)
               : byte;
  }

  static constexpr uint8_t BitOf(size_t position) {
    return static_cast<uint8_t>(position % kBitsPerByte);
  }

  // The byte that holds `position`, from the member and not through
  // operator[], which would report a position far beyond N a second time.
  constexpr uint8_t const& ByteOf(size_t position) const {
    return bytes_.elements[position / kBitsPerByte];
  }

  uint8_t& ByteOf(size_t position) {
    return bytes_.elements[position / kBitsPerByte];
  }

  static uint_fast8_t CountOf(uint8_t byte) {
    uint_fast8_t bits{0u};
    for (uint_fast8_t position{0u}; position < kBitsPerByte; ++position) {
      if (Bit<uint8_t>::ReadBit(byte, static_cast<uint8_t>(position))) {
        ++bits;
      }
    }
    return bits;
  }

  Bytes bytes_{};
};

}  // namespace utl

#endif  // UTL_SRC_UTL_BITSET_H_
