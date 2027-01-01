// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*!
 * \file
 * \brief Integers to text and back, and a float from text: std::to_chars() and
 *        std::from_chars(), from C++17, for gnu++11, with a Result or a Status
 *        in place of `std::errc`.
 *
 * A number is converted in the width of its type: to_chars() of a `uint8_t`
 * links an 8-bit division only, where `Serial.print()` of one links the 32-bit
 * division of an `unsigned long`.
 */

#ifndef UTL_SRC_UTL_CHARCONV_H_
#define UTL_SRC_UTL_CHARCONV_H_

#include <stddef.h>
#include <stdint.h>

#include "utl/charconv_error.h"
#include "utl/internal/charconv.h"
#include "utl/internal/type_traits.h"
#include "utl/result.h"
#include "utl/span.h"
#include "utl/status.h"
#include "utl/string_view.h"

namespace utl {

/*!
 * \brief Writes `value` in `base` into [`first`, `last`), as std::to_chars().
 *
 * A minus for a negative value, no plus, and digits beyond 9 in lower case; no
 * `'\0'` at the end.
 *
 * \code{.cpp}
 * char buffer[4];
 * utl::to_chars(buffer, buffer + 4, uint8_t{42});  // buffer + 2, "42"
 * \endcode
 *
 * \tparam T An integer other than `bool`; checked when compiled.
 * \param[out] first Where the text begins.
 * \param[in] last Where the room for it ends.
 * \param[in] value The number.
 * \param[in] base The base, 2 to 36.
 * \return The end of what was written, or CharconvError::kValueTooLarge if the
 *         text does not fit, or CharconvError::kInvalidArgument for a base not
 *         2 to 36. On an error, what lies in [`first`, `last`) is unspecified,
 *         as in the standard.
 *
 * \stddiff The base is a `uint8_t`, not an `int`: it lies in 2 to 36, and on
 *          the AVR an `int` takes two registers. A base not 2 to 36 gives an
 *          error where the standard leaves it undefined. No floating point: a
 *          correct to_chars() of a `double` would not fit on an Uno, and
 *          avr-libc has `dtostrf()`.
 */
template <typename T>
Result<char*> to_chars(char* first, char const* last, T value,
                       uint8_t base = internal::kDecimal) {
  static_assert(internal::IsCharconvInteger<T>::kValue,
                "to_chars: T is an integer other than bool; floating point is "
                "left out, see dtostrf() of avr-libc");
  if (!internal::IsBase(base)) {
    return CharconvError::kInvalidArgument;
  }
  bool const negative{internal::SignOf<T>::IsNegative(value)};
  char* digits{first};
  if (negative) {
    if (digits == last) {
      return CharconvError::kValueTooLarge;
    }
    *digits++ = '-';
  }
  return internal::WriteDigits(digits, last,
                               internal::Magnitude(value, negative), base);
}

/*!
 * \brief Writes `value` into `buffer`, as above, and returns the text written.
 *
 * The text is a view of the front of `buffer`, to print or to compare.
 *
 * \code{.cpp}
 * utl::array<char, 6> buffer;
 * utl::to_chars(buffer, -273);  // "-273"
 * \endcode
 *
 * \tparam T An integer other than `bool`.
 * \param[out] buffer Where to write.
 * \param[in] value The number.
 * \param[in] base The base, 2 to 36.
 * \return The text, or an error as above.
 */
template <typename T,
          /*
           * Not for to_chars(buffer, buffer + 8, value) of a char array, which
           * the overload above takes: else T would be char*, and the array a
           * span, and clang finds the two overloads equally good.
           */
          typename = internal::EnableIf<!internal::IsPointer<T>::kValue>>
Result<string_view> to_chars(span<char> buffer, T value,
                             uint8_t base = internal::kDecimal) {
  char* const first{buffer.data()};
  Result<char*> const end{to_chars(first, first + buffer.size(), value, base)};
  if (!end.IsOk()) {
    return *end.error();
  }
  return string_view{first, static_cast<size_t>(end.value() - first)};
}

/*!
 * \brief Where from_chars() stopped, and whether it read a number, as
 *        std::from_chars_result.
 *
 * \stddiff A Status in place of `std::errc`, ok or a CharconvError.
 */
struct [[nodiscard]] from_chars_result {
  /*!
   * \brief Behind the number, on CharconvError::kOutOfRange as well, as a
   *        parser needs to go on behind it; the first char where no number
   *        begins.
   */
  // T-13: no initializer, which in gnu++11 would make it no aggregate and
  // from_chars_result{first, error} not compile; the standard's has none.
  char const* ptr;
  /*! \brief Ok, or the CharconvError the read gave. */
  Status ec;
};

/*!
 * \brief Reads an integer in `base` from the front of [`first`, `last`) into
 *        `value`, as std::from_chars().
 *
 * It reads only what the standard reads: a minus for a signed T, no plus, no
 * space, no `0x`; digits beyond 9 in either case. It stops at the first char
 * that is not one of the number's digits.
 *
 * \tparam T An integer other than `bool`; checked when compiled.
 * \param[in] first Where the text begins.
 * \param[in] last Where it ends.
 * \param[out] value The number read; left as it is on an error.
 * \param[in] base The base, 2 to 36.
 * \return Where the number ends, which may be `last`, and ok;
 *         CharconvError::kInvalidArgument at `first` if no number begins there
 *         or for a base not 2 to 36; CharconvError::kOutOfRange behind the
 *         digits if the number does not fit into T.
 *
 * \stddiff The base is a `uint8_t`, as for to_chars().
 */
template <typename T>
from_chars_result from_chars(char const* first, char const* last, T& value,
                             uint8_t base = internal::kDecimal) {
  static_assert(internal::IsCharconvInteger<T>::kValue,
                "from_chars: T is an integer other than bool; a float is read "
                "from a pointer pair without a base, a double not at all");
  if (!internal::IsBase(base)) {
    return from_chars_result{first, CharconvError::kInvalidArgument};
  }
  char const* in{first};
  bool const negative{internal::SignOf<T>::ReadMinus(in, last)};
  char const* const digits{in};
  internal::UnsignedOf<T> magnitude{0};
  bool const fits{internal::ReadDigits(
      in, last, base, internal::MagnitudeLimit<T>(negative), magnitude)};
  if (in == digits) {
    return from_chars_result{first, CharconvError::kInvalidArgument};
  }
  if (!fits) {
    return from_chars_result{in, CharconvError::kOutOfRange};
  }
  value = internal::FromMagnitude<T>(magnitude, negative);
  return from_chars_result{in, Status::Ok()};
}

/*!
 * \brief Reads a decimal number from the front of [`first`, `last`) into the
 *        float `value`, as std::from_chars() in its general format.
 *
 * It reads only what the standard reads: a minus, digits with a point among or
 * behind them, at least one digit, and an exponent, `e` or `E` with a sign and
 * digits, which is read only where it has a digit. No plus in front, no space,
 * no `0x`. Rounded as the C library rounds it, by strtof(); on the AVR, where
 * a float is computed in software, the first call links that library's
 * soft-float routines, some 2 KiB of flash.
 *
 * \code{.cpp}
 * char const text[] = "2.5e-1,7";
 * float value{};
 * utl::from_chars(text, text + 8, value);  // text + 6, 0.25F
 * \endcode
 *
 * \param[in] first Where the text begins.
 * \param[in] last Where it ends.
 * \param[out] value The number read; left as it is on an error.
 * \return Where the number ends, which may be `last`, and ok;
 *         CharconvError::kInvalidArgument at `first` if no number begins there;
 *         CharconvError::kOutOfRange behind the number, its exponent included,
 *         if it lies beyond the largest float, rounds to 0 though its digits
 *         are not all 0, or has more than 4999 digits between its point and its
 *         first significant digit.
 *
 * \stddiff No `inf`, no `nan`, no `chars_format`, and no overload for a
 *          `string_view`: a sketch reads a measured or a set value, which is
 *          finite and decimal. No `double` (coding-style.md H-7). More than
 *          4999 digits between the point and the first significant digit are
 *          out of range whatever the exponent, so that the exponents add up in
 *          16 bits. Digits behind the twentieth significant one count only as
 *          whether they are all 0, which can round otherwise than the standard
 *          where a halfway point between two floats needs more digits than
 *          that. The C library may set `errno`, as strtof() does for a value it
 *          rounds to a subnormal one.
 */
from_chars_result from_chars(char const* first, char const* last, float& value);

/*!
 * \brief Reads an integer from the front of `text`, as above, and returns it.
 *
 * `text` then begins after the number; on an error it is left as it is.
 *
 * \code{.cpp}
 * utl::string_view line{"42,7"};
 * utl::from_chars<uint8_t>(line);  // 42; line is ",7"
 * \endcode
 *
 * \tparam T The integer to read, named in the call.
 * \param[in,out] text The text to read from, shortened by what was read.
 * \param[in] base The base, 2 to 36.
 * \return The number, or an error as above.
 */
template <typename T>
Result<T> from_chars(string_view& text, uint8_t base = internal::kDecimal) {
  T value{};
  char const* const first{text.data()};
  from_chars_result const read{
      from_chars(first, first + text.size(), value, base)};
  if (!read.ec.IsOk()) {
    return *read.ec.error();
  }
  text.remove_prefix(static_cast<size_t>(read.ptr - first));
  return value;
}

/*!
 * \brief Reads `text` as a decimal number, if it is one and nothing else.
 *
 * For a text that is to hold the number alone, as a setting or an argument;
 * from_chars() reads one from the front of a text that goes on.
 *
 * \code{.cpp}
 * utl::ParseNumber<uint8_t>("42");   // 42
 * utl::ParseNumber<uint8_t>("42a");  // CharconvError::kInvalidArgument
 * \endcode
 *
 * \tparam T The number to read, named in the call: an integer other than
 *           `bool`, or a `float`; checked when compiled.
 * \param[in] text The text, read as from_chars() reads it: no plus, no space.
 * \return The number; CharconvError::kInvalidArgument if the text is none or
 *         holds more than it; CharconvError::kOutOfRange if it does not fit
 *         into T.
 */
template <typename T>
Result<T> ParseNumber(string_view text) {
  T value{};
  from_chars_result const read{from_chars(text.begin(), text.end(), value)};
  if (read.ptr != text.end()) {
    return CharconvError::kInvalidArgument;
  }
  if (!read.ec.IsOk()) {
    return *read.ec.error();
  }
  return value;
}

}  // namespace utl

#endif  // UTL_SRC_UTL_CHARCONV_H_
