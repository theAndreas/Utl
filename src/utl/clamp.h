// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*!
 * \file
 * \brief A value kept within two bounds: std::clamp() of C++17, which avr-gcc
 *        lacks with the rest of the standard library.
 */

#ifndef UTL_SRC_UTL_CLAMP_H_
#define UTL_SRC_UTL_CLAMP_H_

#include "utl/min_max.h"

namespace utl {

/*!
 * \brief Returns `value` kept within `least` and `most`, as std::clamp().
 *
 * \code{.cpp}
 * int8_t const speed{utl::Clamp(wanted, kSlowest, kFastest)};
 * \endcode
 *
 * \tparam Value A type that `<` compares; all three arguments are of it, so
 *               that those of different types are converted by the caller, as
 *               `utl::Clamp<int16_t>(offset, 0, 300)`.
 * \param[in] value The value.
 * \param[in] least The lower bound.
 * \param[in] most The upper bound.
 * \return A copy of `least` where `value` lies below it, of `most` where it
 *         lies above, else of `value`, as where it equals a bound.
 * \pre `most` is not less than `least`; where it is, the result is `most` of
 *      any integer.
 *
 * \stddiff Named Clamp() as Min() and Max() are, beside which it stands, and
 *          returns a copy, for the reason Min() gives. Integers with the bounds
 *          the wrong way round are no undefined behaviour. And no overload that
 *          takes a comparison of the caller's.
 */
template <typename Value>
constexpr Value Clamp(Value const& value, Value const& least,
                      Value const& most) {
  return Min(Max(value, least), most);
}

}  // namespace utl

#endif  // UTL_SRC_UTL_CLAMP_H_
