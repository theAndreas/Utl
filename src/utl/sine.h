// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*!
 * \file
 * \brief The sine and the cosine in whole numbers, by a table in flash, which
 *        the standard library has for a `float` alone.
 */

#ifndef UTL_SRC_UTL_SINE_H_
#define UTL_SRC_UTL_SINE_H_

#include <stdint.h>

namespace utl {

/*! \brief A quarter turn, in 256ths of a turn, as Sine() takes an angle. */
constexpr uint8_t kQuarterTurn{64u};
/*! \brief Half a turn, in 256ths of a turn. */
constexpr uint8_t kHalfTurn{2u * kQuarterTurn};

/*!
 * \brief Returns the sine of `angle` times 127, rounded.
 *
 * An angle counts 256 steps a turn, so that a `uint8_t` that is counted on
 * wraps around where the turn ends, and nothing is computed in `float`:
 *
 * \code{.cpp}
 * angle = static_cast<uint8_t>(angle + 1u);  // 255 + 1 is 0, a turn done
 * int8_t const height{utl::Sine(angle)};
 * \endcode
 *
 * It reads a table of a quarter wave, 65 bytes of flash, and takes the other
 * quarters from it by symmetry.
 *
 * \param[in] angle The angle, in 256ths of a turn.
 * \return -127 to 127: 0 at 0, 127 at a quarter turn, -127 at three quarters.
 */
int8_t Sine(uint8_t angle);

/*!
 * \brief Returns the cosine of `angle` times 127, rounded: the sine a quarter
 *        turn on.
 *
 * \param[in] angle The angle, in 256ths of a turn.
 * \return -127 to 127: 127 at 0, 0 at a quarter turn, -127 at a half.
 */
int8_t Cosine(uint8_t angle);

}  // namespace utl

#endif  // UTL_SRC_UTL_SINE_H_
