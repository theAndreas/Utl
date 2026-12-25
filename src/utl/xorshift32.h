// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*!
 * \file
 * \brief Xorshift32, a small generator of pseudo-random numbers, where avr-gcc
 *        has no `<random>`.
 */

#ifndef UTL_SRC_UTL_XORSHIFT32_H_
#define UTL_SRC_UTL_XORSHIFT32_H_

#include <stdint.h>

namespace utl {
/*! \cond */
namespace internal {

// The state of Marsaglia's paper, which stands in for a seed of 0.
constexpr uint32_t kSeedInsteadOfZero{2463534242u};

/*
 * 2^32 divided by the golden ratio, odd: a seed times it, Knuth's Fibonacci
 * hashing, spreads seeds next to each other over the whole state, and as an
 * odd factor turns no seed but 0 into 0.
 */
constexpr uint32_t kSeedSpreader{0x9E3779B9u};

}  // namespace internal
/*! \endcond */

/*!
 * \brief A generator of pseudo-random numbers of 32 bits, Marsaglia's xorshift
 *        of the shifts 13, 17 and 5.
 *
 * Each call gives the next number of a sequence that the seed decides and
 * that repeats only after 2^32 - 1 numbers, the same on every target. It is
 * no source of chance of its own: a sketch seeds it with what differs from
 * one start to the next, as the noise of `analogRead()` of a pin that is not
 * connected, and a test with a fixed seed, so that it knows the numbers.
 * Not for cryptography.
 *
 * \code{.cpp}
 * utl::Xorshift32 generator{2463534242u};
 *
 * void setup() {
 *   generator = utl::Xorshift32{static_cast<uint32_t>(analogRead(A0))};
 * }
 *
 * void loop() {
 *   uint32_t const column{generator.Below(8u)};  // 0 to 7
 *   // ...
 * }
 * \endcode
 *
 * It takes 4 bytes of RAM, its state, and a call takes three shifts and
 * three exclusive ors of 32 bits. On the AVR, operator() takes 106 bytes of
 * flash, and Below() 52 more and the division of 32 bits of the compiler's
 * library, which many a sketch links already.
 */
class Xorshift32 {
 public:
  /*!
   * \brief Makes the generator of `seed`, when compiling where it can.
   *
   * Seeds next to each other, as `analogRead()` gives them, start far apart:
   * the seed is spread over the state first, as the first number of xorshift
   * of a small state follows the state closely.
   *
   * \param[in] seed The seed; 0, which would give 0 for good, gives the numbers
   *                 of Marsaglia's seed, 2463534242.
   */
  constexpr explicit Xorshift32(uint32_t seed)
      : state_{(seed == 0u) ? internal::kSeedInsteadOfZero
                            : (seed * internal::kSeedSpreader)} {}

  /*! \brief Returns the next number, 1 to 2^32 - 1. */
  uint32_t operator()();

  /*!
   * \brief Returns the next number below `bound`, from 0.
   *
   * The remainder of the next number divided by `bound`: a number below a
   * small bound, as of the entries of a table or the sides of a die, comes
   * as often as another, but for a difference of no more than 1 in 2^32 /
   * `bound`.
   *
   * \param[in] bound The number to stay below.
   * \return The number, 0 to `bound` - 1; 0 for a `bound` of 0 or 1.
   */
  uint32_t Below(uint32_t bound);

 private:
  uint32_t state_;
};

}  // namespace utl

#endif  // UTL_SRC_UTL_XORSHIFT32_H_
