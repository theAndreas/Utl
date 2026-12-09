// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*!
 * \file
 * \brief The lesser and the greater of two values: std::min() and std::max(),
 *        which avr-gcc lacks with the rest of the standard library.
 */

#ifndef UTL_SRC_UTL_MIN_MAX_H_
#define UTL_SRC_UTL_MIN_MAX_H_

namespace utl {

/*!
 * \brief Returns the lesser of `a` and `b`, as std::min().
 *
 * In place of a condition that assigns, and of the AVR core's `min()`, a
 * macro that evaluates the value it returns twice:
 *
 * \code{.cpp}
 * uint8_t const level{utl::Min(reading, kLevelMax)};
 * \endcode
 *
 * \tparam Value A type that `<` compares; both arguments are of it, so that two
 *               of different types are converted by the caller, as
 *               `utl::Min<uint16_t>(count, 300)`.
 * \param[in] a The first value.
 * \param[in] b The second value.
 * \return A copy of `a` or `b`, whichever is less; of `a` if neither is.
 *
 * \stddiff Named Min() rather than min(): the Arduino core of the AVR defines
 *          `min(a, b)` as a macro, which expands every call of a function of
 *          that name, `utl::min(a, b)` as well. And it returns a copy, where
 *          std::min() returns a reference to an argument, which dangles once a
 *          temporary passed for it is gone, as a constant in
 *          `uint8_t const& level = std::min(reading, uint8_t{5});`.
 */
template <typename Value>
constexpr Value Min(Value const& a, Value const& b) {
  return (b < a) ? b : a;
}

/*!
 * \brief Returns the greater of `a` and `b`, as std::max().
 *
 * \code{.cpp}
 * uint8_t const level{utl::Max(reading, kLevelMin)};
 * \endcode
 *
 * \tparam Value A type that `<` compares, as for Min().
 * \param[in] a The first value.
 * \param[in] b The second value.
 * \return A copy of `a` or `b`, whichever is greater; of `a` if neither is.
 *
 * \stddiff Named Max() rather than max(), and returns a copy, for the reasons
 *          Min() gives.
 */
template <typename Value>
constexpr Value Max(Value const& a, Value const& b) {
  return (a < b) ? b : a;
}

}  // namespace utl

#endif  // UTL_SRC_UTL_MIN_MAX_H_
