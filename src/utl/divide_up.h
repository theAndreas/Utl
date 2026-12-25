// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*!
 * \file
 * \brief A division that rounds up, which the standard library has not.
 */

#ifndef UTL_SRC_UTL_DIVIDE_UP_H_
#define UTL_SRC_UTL_DIVIDE_UP_H_

#include "utl/internal/type_traits.h"

namespace utl {

/*!
 * \brief Returns `dividend` by `divisor`, rounded up: the least whole number
 *        that, times `divisor`, is at least `dividend`.
 *
 * For how many it takes to hold or to last, as the bytes of a row of bits:
 *
 * \code{.cpp}
 * constexpr uint16_t kBytes{utl::DivideUp<uint16_t>(kLeds, 8u)};
 * \endcode
 *
 * It overflows for no two values, as `(dividend + divisor - 1) / divisor` does
 * near the end of the type, and divides in the width of the type, so that
 * two of `uint16_t` cost the AVR no division of 32 bits.
 *
 * \tparam Unsigned An unsigned integer other than bool, checked when compiled;
 *                  both arguments are of it, as for Min().
 * \param[in] dividend The number to divide.
 * \param[in] divisor The number to divide by.
 * \return The quotient, one more where the division leaves a remainder.
 * \pre `divisor` is not 0, by which a division is undefined.
 */
template <typename Unsigned>
constexpr Unsigned DivideUp(Unsigned dividend, Unsigned divisor) {
  static_assert(internal::IsIntegral<Unsigned>::kValue &&
                    !internal::IsSame<Unsigned, bool>::kValue &&
                    !internal::IsSigned<Unsigned>::kValue,
                "DivideUp: Unsigned is an unsigned integer other than bool");
  return static_cast<Unsigned>((dividend / divisor) +
                               (((dividend % divisor) == 0u) ? 0u : 1u));
}

}  // namespace utl

#endif  // UTL_SRC_UTL_DIVIDE_UP_H_
