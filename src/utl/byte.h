// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*!
 * \file
 * \brief A byte of raw data, as std::byte of C++17, for gnu++11.
 */

#ifndef UTL_SRC_UTL_BYTE_H_
#define UTL_SRC_UTL_BYTE_H_

#include "utl/internal/type_traits.h"

namespace utl {

/*!
 * \brief A byte of raw data, as std::byte: a register, a byte of a frame or off
 *        a bus, which is bits and no number.
 *
 * It takes the bitwise operators and no arithmetic, and converts to no number
 * but by to_integer(), so that a byte of data is not added to a count by
 * mistake. A number of eight bits is a `uint8_t`:
 *
 * \code{.cpp}
 * utl::byte const status{static_cast<utl::byte>(Wire.read())};
 * bool const ready{(status & kReady) != utl::byte{}};
 * uint8_t const count{utl::to_integer<uint8_t>(status & kCountMask)};
 * \endcode
 *
 * It may alias an object of any type, as std::byte and `unsigned char` do: a
 * write through a `utl::byte*` is seen by a read of the object it points into.
 * The standard grants that to its own type alone, so GCC's `may_alias` grants
 * it here, which clang and avr-gcc 7 take too.
 *
 * \stddiff Made of an integer by a `static_cast` only: braces, as
 *          `utl::byte{0x12}`, take one from C++17 on, as for std::byte, and in
 *          C++11 refuse it. `utl::byte{}` is zero in every standard.
 */
enum class __attribute__((__may_alias__)) byte : unsigned char {};

/*!
 * \brief Returns the bits of `value` as an `Integer`, as std::to_integer().
 *
 * \tparam Integer A bool or an integer; checked when compiled.
 * \param[in] value A byte.
 * \return `value` converted to `Integer`: 0 to 255 for an unsigned type or one
 *         wider than a char, the same bits as a negative number from 0x80 for a
 *         `signed char`, and whether any bit is set for a `bool`.
 *
 * \stddiff Of a type that is no integer, the build stops at a static_assert
 *          that says why, where std::to_integer() leaves the overload set.
 */
template <typename Integer>
constexpr Integer to_integer(byte value) noexcept {
  static_assert(internal::IsIntegral<Integer>::kValue,
                "to_integer: Integer is a bool or an integer");
  return static_cast<Integer>(static_cast<unsigned char>(value));
}

/*!
 * \brief Returns the bits set in `left`, in `right` or in both.
 *
 * \param[in] left A byte.
 * \param[in] right Another byte.
 * \return A byte of those bits.
 */
constexpr byte operator|(byte left, byte right) noexcept {
  return static_cast<byte>(static_cast<unsigned char>(
      static_cast<unsigned int>(left) | static_cast<unsigned int>(right)));
}

/*!
 * \brief Returns the bits set in both `left` and `right`.
 *
 * \param[in] left A byte.
 * \param[in] right Another byte.
 * \return A byte of those bits.
 */
constexpr byte operator&(byte left, byte right) noexcept {
  return static_cast<byte>(static_cast<unsigned char>(
      static_cast<unsigned int>(left) & static_cast<unsigned int>(right)));
}

/*!
 * \brief Returns the bits set in one of `left` and `right`, not in both.
 *
 * \param[in] left A byte.
 * \param[in] right Another byte.
 * \return A byte of those bits.
 */
constexpr byte operator^(byte left, byte right) noexcept {
  return static_cast<byte>(static_cast<unsigned char>(
      static_cast<unsigned int>(left) ^ static_cast<unsigned int>(right)));
}

/*!
 * \brief Returns `value` with each of its eight bits flipped.
 *
 * \param[in] value A byte.
 * \return A byte of the bits clear in `value`.
 */
constexpr byte operator~(byte value) noexcept {
  return static_cast<byte>(
      static_cast<unsigned char>(~static_cast<unsigned int>(value)));
}

/*!
 * \brief Returns `value` shifted left by `count` bits; what leaves the byte is
 *        lost, and zeros come in.
 *
 * \tparam Count A bool or an integer; checked when compiled.
 * \param[in] value A byte.
 * \param[in] count The bits to shift by.
 * \pre `count` lies from 0 to below the width of `unsigned int`, 16 bits on the
 *      AVR: a negative shift, or one by as much, is undefined, as for
 *      std::byte. A count from 8 gives zero.
 *
 * \stddiff Of a count that is no integer, the build stops at a static_assert
 *          that says why, where the standard's leaves the overload set.
 */
template <typename Count>
constexpr byte operator<<(byte value, Count count) noexcept {
  static_assert(internal::IsIntegral<Count>::kValue,
                "byte: a shift's count is a bool or an integer");
  return static_cast<byte>(static_cast<unsigned char>(
      static_cast<unsigned int>(value) << static_cast<unsigned int>(count)));
}

/*!
 * \brief Returns `value` shifted right by `count` bits; zeros come in.
 *
 * \tparam Count A bool or an integer; checked when compiled.
 * \param[in] value A byte.
 * \param[in] count The bits to shift by.
 * \pre `count` lies from 0 to below the width of `unsigned int`, as for
 *      operator<<().
 *
 * \stddiff As operator<<().
 */
template <typename Count>
constexpr byte operator>>(byte value, Count count) noexcept {
  static_assert(internal::IsIntegral<Count>::kValue,
                "byte: a shift's count is a bool or an integer");
  return static_cast<byte>(static_cast<unsigned char>(
      static_cast<unsigned int>(value) >> static_cast<unsigned int>(count)));
}

/*!
 * \brief Sets in `left` the bits set in `right`.
 *
 * \param[in,out] left The byte to change.
 * \param[in] right The bits to set.
 * \return `left`.
 *
 * \stddiff Not `constexpr`, which a function that assigns can be from C++14
 *          only; the same for the other assignments.
 */
inline byte& operator|=(byte& left, byte right) noexcept {
  left = left | right;
  return left;
}

/*!
 * \brief Clears in `left` the bits clear in `right`.
 *
 * \param[in,out] left The byte to change.
 * \param[in] right The bits to keep.
 * \return `left`.
 */
inline byte& operator&=(byte& left, byte right) noexcept {
  left = left & right;
  return left;
}

/*!
 * \brief Flips in `left` the bits set in `right`.
 *
 * \param[in,out] left The byte to change.
 * \param[in] right The bits to flip.
 * \return `left`.
 */
inline byte& operator^=(byte& left, byte right) noexcept {
  left = left ^ right;
  return left;
}

/*!
 * \brief Shifts `value` left by `count` bits, as operator<<().
 *
 * \tparam Count A bool or an integer; checked when compiled.
 * \param[in,out] value The byte to change.
 * \param[in] count The bits to shift by.
 * \return `value`.
 * \pre As operator<<().
 */
template <typename Count>
byte& operator<<=(byte& value, Count count) noexcept {
  value = value << count;
  return value;
}

/*!
 * \brief Shifts `value` right by `count` bits, as operator>>().
 *
 * \tparam Count A bool or an integer; checked when compiled.
 * \param[in,out] value The byte to change.
 * \param[in] count The bits to shift by.
 * \return `value`.
 * \pre As operator<<().
 */
template <typename Count>
byte& operator>>=(byte& value, Count count) noexcept {
  value = value >> count;
  return value;
}

}  // namespace utl

#endif  // UTL_SRC_UTL_BYTE_H_
