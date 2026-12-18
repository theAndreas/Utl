// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*!
 * \file
 * \brief The limits of the arithmetic types: std::numeric_limits, which avr-gcc
 *        lacks with the rest of the standard library.
 *
 * Named after the standard's header, not after its class as F-3 asks, so that
 * a reader finds it where the standard has it: `<limits>`, `utl/limits.h`.
 */

#ifndef UTL_SRC_UTL_LIMITS_H_
#define UTL_SRC_UTL_LIMITS_H_

#include <stdint.h>

#include "utl/bit.h"
#include "utl/internal/type_traits.h"

namespace utl {

/*! \cond */
namespace internal {

// The bits of a byte, on every target GCC builds for.
constexpr int kBitsPerByte{__CHAR_BIT__};

/*
 * log10(2) is 0.30103, and so is 643 / 2136, close enough that
 * bits * 643 / 2136 rounds down to the decimal digits of every integer up to
 * 64 bits, as libstdc++ computes them. In 32 bits, as 64 * 643 is more than
 * the 16 bits of an int on the AVR hold.
 */
constexpr int32_t kLog10Of2Numerator{643};
constexpr int32_t kLog10Of2Denominator{2136};
constexpr int DecimalDigits(int bits) {
  return static_cast<int>((static_cast<int32_t>(bits) * kLog10Of2Numerator) /
                          kLog10Of2Denominator);
}

// The bits of uint64_t, the widest integer numeric_limits takes.
constexpr int kWidestBits{static_cast<int>(sizeof(uint64_t)) * kBitsPerByte};

// The bits that hold the value of Integer, its sign bit not counted.
template <typename Integer>
constexpr int ValueBits() {
  return (static_cast<int>(sizeof(Integer)) * kBitsPerByte) -
         (IsSigned<Integer>::kValue ? 1 : 0);
}

// The bits of uint64_t above those that hold the value of Integer: how far
// all ones of uint64_t are shifted down to the greatest Integer.
template <typename Integer>
constexpr uint8_t BitsAboveValue() {
  return static_cast<uint8_t>(kWidestBits - ValueBits<Integer>());
}

/*
 * Whether Number is an integer numeric_limits takes: not bool, and none wider
 * than uint64_t, as __int128 of a 64-bit host, whose Max() would shift
 * uint64_t by more than its bits.
 */
template <typename Number>
struct IsLimitedInteger {
  static constexpr bool kValue{IsIntegral<Number>::kValue &&
                               !IsSame<Number, bool>::kValue &&
                               (sizeof(Number) <= sizeof(uint64_t))};
};

// Whether numeric_limits knows Number: such an integer, a float or a double.
template <typename Number>
struct HasLimits {
  static constexpr bool kValue{IsLimitedInteger<Number>::kValue ||
                               IsSame<Number, float>::kValue ||
                               IsSame<Number, double>::kValue};
};

// The least value of Integer: below 0 where it is signed, and 0 where not,
// apart so that an unsigned one has no minus (T-25).
template <typename Integer, bool = IsSigned<Integer>::kValue>
struct LeastInteger {
  static constexpr Integer Below(Integer greatest) {
    return static_cast<Integer>(-greatest - 1);
  }
};
template <typename Integer>
struct LeastInteger<Integer, false> {
  static constexpr Integer Below(Integer /*greatest*/) {
    return static_cast<Integer>(0);
  }
};

/*
 * The limits of Number, which numeric_limits gives a sketch. None of a type
 * that has none, so that numeric_limits' own assertion is what it reports
 * first. Only read in constant expressions, never bound to a reference, so
 * that the members need no definition outside the class before C++17.
 */
template <typename Number, bool = IsLimitedInteger<Number>::kValue>
struct LimitsOf {};

// Those of an integer are worked out of its width and sign.
template <typename Integer>
struct LimitsOf<Integer, true> {
  static constexpr bool kSigned{IsSigned<Integer>::kValue};
  static constexpr bool kInteger{true};
  static constexpr int kDigits{ValueBits<Integer>()};
  static constexpr int kDigits10{DecimalDigits(kDigits)};
  static constexpr Integer Max() {
    return static_cast<Integer>(Bit<uint64_t>::ShiftDown(
        Bit<uint64_t>::Invert(0u), BitsAboveValue<Integer>()));
  }
  static constexpr Integer Min() { return LeastInteger<Integer>::Below(Max()); }
  static constexpr Integer Lowest() { return Min(); }
};

/*
 * H-7: a float or double is named here for its limits only, none computed.
 * Those are the compiler's, so that a build with -mdouble=64 gets the ones of
 * the double it has.
 */
template <>
struct LimitsOf<float, false> {
  static constexpr bool kSigned{true};
  static constexpr bool kInteger{false};
  static constexpr int kDigits{__FLT_MANT_DIG__};
  static constexpr int kDigits10{__FLT_DIG__};
  static constexpr float Min() { return __FLT_MIN__; }
  static constexpr float Max() { return __FLT_MAX__; }
  static constexpr float Lowest() { return -__FLT_MAX__; }
};
template <>
struct LimitsOf<double, false> {
  static constexpr bool kSigned{true};
  static constexpr bool kInteger{false};
  static constexpr int kDigits{__DBL_MANT_DIG__};
  static constexpr int kDigits10{__DBL_DIG__};
  static constexpr double Min() { return __DBL_MIN__; }
  static constexpr double Max() { return __DBL_MAX__; }
  static constexpr double Lowest() { return -__DBL_MAX__; }
};

}  // namespace internal
/*! \endcond */

/*!
 * \brief The limits of the arithmetic type `Number`, as std::numeric_limits.
 *
 * Each integer has its own on each target, worked out of its width and sign:
 * an `int` holds 32767 at most on the AVR and 2147483647 on a 32-bit one.
 * Those of `float` and `double` are the compiler's: a `double` has the limits
 * of a float where it is one, as on the AVR unless built with `-mdouble=64`.
 *
 * \code{.cpp}
 * constexpr uint8_t kAnimations{12};
 * static_assert(kAnimations <= utl::numeric_limits<uint16_t>::digits,
 *               "one bit of the mask per animation");
 * uint16_t const most{utl::numeric_limits<uint16_t>::Max()};
 * \endcode
 *
 * \tparam Number An integer type other than `bool`, or `float` or `double`;
 *                const, volatile or neither.
 *
 * \stddiff The members is_signed, is_integer, digits, digits10, Min(), Max()
 *          and Lowest(), none of the others. The three functions are named as
 *          Utl's Min() and Max() are, as the Arduino core of the AVR defines
 *          `min(a, b)` and `max(a, b)` as macros, which expand a call of
 *          `numeric_limits<int>::max()` too. `bool` and `long double`, which
 *          the standard has limits of, do not compile: a `bool` taken for a
 *          number is more likely a mistake than meant, and H-7 keeps
 *          `long double` out. Nor does any other type, a class among them,
 *          where the standard's gives zeros. `double` is in, though Utl's own
 *          code computes in none: a limit names it only.
 */
template <typename Number>
class numeric_limits {
  static_assert(internal::HasLimits<internal::RemoveCv<Number>>::kValue,
                "numeric_limits: Number is an integer other than bool, of 64 "
                "bits at most, or float or double");

  // Those of a const or volatile Number are those of Number, and so are the
  // values the functions return.
  using Value = internal::RemoveCv<Number>;
  using Limits = internal::LimitsOf<Value>;

 public:
  /*! \brief Whether `Number` holds values below 0. */
  static constexpr bool is_signed{Limits::kSigned};

  /*! \brief Whether `Number` is an integer. */
  static constexpr bool is_integer{Limits::kInteger};

  /*!
   * \brief The binary digits of `Number`: of the value of an integer, its sign
   *        not counted, and of the mantissa of a float or double.
   */
  static constexpr int digits{Limits::kDigits};

  /*! \brief The decimal digits of which `Number` holds every value. */
  static constexpr int digits10{Limits::kDigits10};

  /*!
   * \brief Returns the least value of an integer, below 0 if it is signed, and
   *        the least positive normal value of a float or double, as the
   *        standard's min().
   */
  static constexpr Value Min() { return Limits::Min(); }

  /*! \brief Returns the greatest finite value of `Number`. */
  static constexpr Value Max() { return Limits::Max(); }

  /*! \brief Returns the least finite value of `Number`, below 0 for a float. */
  static constexpr Value Lowest() { return Limits::Lowest(); }
};

/*! \cond */
/*
 * Before C++17 a static constexpr member that is bound to a reference, as by
 * Min(), wants a definition outside its class; of a template it stands in the
 * header, once in every program.
 */
#if __cplusplus < 201703L
template <typename Number>
constexpr bool numeric_limits<Number>::is_signed;
template <typename Number>
constexpr bool numeric_limits<Number>::is_integer;
template <typename Number>
constexpr int numeric_limits<Number>::digits;
template <typename Number>
// `cpplint` reports only the last line that names numeric_limits<>.
// NOLINTNEXTLINE(build/include_what_you_use): utl's own, not <limits>
constexpr int numeric_limits<Number>::digits10;
#endif
/*! \endcond */

}  // namespace utl

#endif  // UTL_SRC_UTL_LIMITS_H_
