// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

#include "utl/charconv.h"

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#include "utl/array.h"
#include "utl/charconv_error.h"
#include "utl/internal/charconv.h"
#include "utl/limits.h"
#include "utl/status.h"

namespace utl {

namespace {

/*
 * A float is read here, strictly and no further than `last`, and written again
 * as a text of its own for the C library to round. strtof() alone would read
 * past `last` where the text goes on, and would take a space, a plus, `inf` and
 * hex, which from_chars() does not; rounding a decimal correctly is what it is
 * for, and doing that here would take arithmetic wider than a float.
 *
 * The text holds the significant digits, no more than kSignificantDigits of
 * them, and an exponent that says where the point lies behind them, so that
 * its length is bounded whatever the number's: 0.000...1 with a thousand
 * zeros is 1e-1001. A digit dropped that is not a zero leaves a 1 behind the
 * others, so that the C library rounds up where the digits dropped are more
 * than the half they look like, as behind a halfway point.
 */
constexpr uint8_t kSignificantDigits{20};

/*
 * How many digits may lie between the point and the first significant digit,
 * and how large an exponent is read; beyond either a float lies on its side.
 * The written one is read up to about twice as far, so that their sum is still
 * beyond any float when the two have opposite signs and one was cut short: a
 * point further away is out of range whatever the exponent, and the sum fits
 * an int of 16 bits.
 */
constexpr int_fast16_t kShiftLimit{4999};
constexpr int_fast16_t kExponentLimit{9999};

// A minus, the digits and the 1 behind them, an `e`, the exponent with its
// minus, and the '\0'.
constexpr size_t kTextSize{1u + kSignificantDigits + 1u + 1u + 6u + 1u};

// The number as it is read, its text written as it goes: the digits are not
// kept a second time, as the stack of an Uno is short.
struct Decimal {
  // All '\0' to begin with, so that what is written is terminated.
  array<char, kTextSize> text{};
  uint_fast8_t length{0};
  // The significant digits in `text`.
  uint_fast8_t count{0};
  // Whether a digit other than 0 was dropped behind the ones kept.
  bool dropped_non_zero{false};
  // The power of ten the digits, read as an integer, are multiplied by.
  int_fast16_t exponent{0};
  // Whether more than kShiftLimit digits lie between the point and the first
  // significant one.
  bool beyond{false};
};

bool IsDecimalDigit(char c) {
  return internal::DigitValue(c) < internal::kDecimal;
}

/*
 * Moves the point of `decimal` by `step`; past kShiftLimit it says so. The
 * digits kept and the exponent make the number 0.d1d2... times 10 to `places`,
 * so that `places` digits lie between the first significant one and a point
 * behind it, and as many zeros as -`places` between a point in front of it and
 * it.
 */
void Shift(Decimal& decimal, int_fast16_t step) {
  int_fast16_t const exponent{decimal.exponent + step};
  int_fast16_t const places{exponent +
                            static_cast<int_fast16_t>(decimal.count)};
  if (((places - 1) > kShiftLimit) || (-places > kShiftLimit)) {
    decimal.beyond = true;
  } else {
    decimal.exponent = exponent;
  }
}

// Takes the digit `c` of the mantissa; a leading zero only moves the point.
void TakeDigit(Decimal& decimal, char c, bool behind_point) {
  bool const leading_zero{(decimal.count == 0u) && (c == '0')};
  bool const kept{!leading_zero && (decimal.count < kSignificantDigits)};
  bool const dropped{!kept && !leading_zero};
  if (kept) {
    decimal.text[decimal.length] = c;
    ++decimal.length;
    ++decimal.count;
  }
  decimal.dropped_non_zero =
      decimal.dropped_non_zero || (dropped && (c != '0'));
  /*
   * Behind the point, each digit but a dropped one makes the digits kept a
   * tenth of what they stand for; in front of it, a dropped one makes them ten
   * times.
   */
  if (behind_point != dropped) {
    Shift(decimal, dropped ? 1 : -1);
  }
}

// Reads the digits of the mantissa and its point; where it ends, `first` if
// it holds no digit.
char const* ReadMantissa(char const* first, char const* last,
                         Decimal& decimal) {
  char const* in{first};
  bool behind_point{false};
  bool any_digit{false};
  for (; in != last; ++in) {
    if (IsDecimalDigit(*in)) {
      TakeDigit(decimal, *in, behind_point);
      any_digit = true;
    } else if ((*in == '.') && !behind_point) {
      behind_point = true;
    } else {
      break;
    }
  }
  return any_digit ? in : first;
}

// Reads an exponent at `first`, `e` or `E`, a sign and digits, into `decimal`;
// where it ends, `first` if there is none.
char const* ReadExponent(char const* first, char const* last,
                         Decimal& decimal) {
  if ((first == last) || ((*first != 'e') && (*first != 'E'))) {
    return first;
  }
  char const* in{first + 1};
  bool negative{false};
  if ((in != last) && ((*in == '+') || (*in == '-'))) {
    negative = (*in == '-');
    ++in;
  }
  if ((in == last) || !IsDecimalDigit(*in)) {
    return first;
  }
  int_fast16_t written{0};
  for (; (in != last) && IsDecimalDigit(*in); ++in) {
    int_fast16_t const digit{internal::DigitValue(*in)};
    // Checked before the product, which overflows an int of 16 bits.
    int_fast16_t const highest{(kExponentLimit - digit) / internal::kDecimal};
    written = (written > highest) ? kExponentLimit
                                  : ((written * internal::kDecimal) + digit);
  }
  decimal.exponent += negative ? -written : written;
  return in;
}

// Ends the text of `decimal` with the 1 for the digits dropped and the
// exponent, as strtof() reads it.
void EndText(Decimal& decimal) {
  int_fast16_t exponent{decimal.exponent};
  if (decimal.dropped_non_zero) {
    decimal.text[decimal.length] = '1';
    ++decimal.length;
    --exponent;
  }
  decimal.text[decimal.length] = 'e';
  ++decimal.length;
  char* const first{decimal.text.data() + decimal.length};
  char const* const last{decimal.text.data() + decimal.text.size() - 1u};
  /*
   * The text keeps a '\0' behind the exponent, for which kTextSize leaves room
   * whatever its value: so to_chars() cannot fail, and its end is not needed.
   */
  static_cast<void>(to_chars(first, last, exponent));
}

float RoundByTheCLibrary(char const* text) {
#ifdef __AVR__
  // avr-libc of the Arduino core has no strtof(); its strtod() is one, as a
  // double is a float there, so the double it returns is none of H-7's.
  static_assert(sizeof(double) == sizeof(float),
                "strtod() of avr-libc reads a double of 32 bits only");
  // NOLINTNEXTLINE(bugprone-unsafe-functions): MISRA 21.2.2, text has its '\0'
  return static_cast<float>(strtod(text, nullptr));
#else
  // NOLINTNEXTLINE(bugprone-unsafe-functions): MISRA 21.2.2, text has its '\0'
  return strtof(text, nullptr);
#endif
}

// Whether `rounded`, of digits that are not all 0, lies beyond a float: on
// either side, or so close to 0 that it became 0.
bool IsOutOfRange(float rounded) {
  // NOLINTNEXTLINE(build/include_what_you_use): utl's, not <limits>
  using Limits = numeric_limits<float>;
  bool const infinite{(rounded > Limits::Max()) ||
                      (rounded < Limits::Lowest())};
  bool const vanished{!(rounded < 0.0F) && !(rounded > 0.0F)};
  return infinite || vanished;
}

}  // namespace

from_chars_result from_chars(char const* first, char const* last,
                             float& value) {
  Decimal decimal{};
  char const* digits{first};
  bool const negative{internal::Sign<true>::ReadMinus(digits, last)};
  if (negative) {
    decimal.text[0] = '-';
    decimal.length = 1u;
  }
  char const* const mantissa_end{ReadMantissa(digits, last, decimal)};
  if (mantissa_end == digits) {
    return from_chars_result{first, CharconvError::kInvalidArgument};
  }
  char const* const end{ReadExponent(mantissa_end, last, decimal)};
  if (decimal.count == 0u) {
    value = negative ? -0.0F : 0.0F;
    return from_chars_result{end, Status::Ok()};
  }
  if (decimal.beyond) {
    return from_chars_result{end, CharconvError::kOutOfRange};
  }
  EndText(decimal);
  float const rounded{RoundByTheCLibrary(decimal.text.data())};
  if (IsOutOfRange(rounded)) {
    return from_chars_result{end, CharconvError::kOutOfRange};
  }
  value = rounded;
  return from_chars_result{end, Status::Ok()};
}

}  // namespace utl
