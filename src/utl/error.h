// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*!
 * \file
 * \brief An error: the group it comes from and a code within that group.
 */

#ifndef UTL_SRC_UTL_ERROR_H_
#define UTL_SRC_UTL_ERROR_H_

#include <Arduino.h>
#include <stddef.h>
#include <stdint.h>

#include "utl/error_group.h"
#include "utl/internal/pgmspace.h"

namespace utl {

/*!
 * \brief An error, always: a group and a code within it.
 *
 * The address of its entry in flash, 2 bytes on the Uno. What a function
 * returns that may succeed is a Status or a Result, which hold an Error only
 * when something went wrong; "no error" is neither an Error nor a code that a
 * group would have to keep free.
 *
 * \code{.cpp}
 * utl::Error const error{FontError::kUnknownChar};
 * error.group().Name();  // "font", never null
 * error.Message();       // "unknown char", once UseFontMessages() was called
 * \endcode
 *
 * Two errors are equal if they are the same entry. As each entry holds its
 * group and its code, the codes of different groups may overlap. A dropped
 * Error warns, as `[[nodiscard]]`: nothing returns one but to be looked at.
 */
class [[nodiscard]] Error {
 public:
  /*!
   * \brief Makes the error of `entry`.
   *
   * \param[in] entry An entry of a group's table, in `PROGMEM`.
   * \pre `entry` is not null: null is the no error of an ok Status, and
   *      group(), code() and PrintTo() would read through it. Only the constant
   *      `nullptr` is refused when compiled.
   */
  constexpr explicit Error(ErrorEntry const* entry) : entry_{entry} {}

  /*! \brief Not of a null pointer, which is the no error of an ok Status. */
  explicit Error(decltype(nullptr)) = delete;

  /*!
   * \brief Makes the error of a code of a group, as `FontError::kUnknownChar`.
   *
   * Implicit, so that `return FontError::kUnknownChar;` and
   * `error == FontError::kUnknownChar` need no function around the code. Only
   * an enum with a `GetErrorTable()` beside it converts:
   *
   * \code{.cpp}
   * // font_error.h
   * enum class FontError : uint8_t { kUnknownChar, kNullText, kCount };
   * extern utl::ErrorTable<FontError> const kFontErrors PROGMEM;
   * constexpr utl::ErrorTable<FontError> const& GetErrorTable(FontError) {
   *   return kFontErrors;
   * }
   *
   * // font_error.cpp
   * char const kName[] PROGMEM = "font";
   * utl::ErrorTable<FontError> const kFontErrors PROGMEM{kName};
   * \endcode
   *
   * \param[in] code The code; its entry is that of `GetErrorTable(code)`. A
   *                 value beyond `kCount`, cast from a number, is the error of
   *                 `kCount`, as ErrorTable::entry() says.
   */
  template <typename Code, typename = decltype(GetErrorTable(Code{}))>
  constexpr Error(Code code)  // NOLINT(runtime/explicit)
      : entry_{GetErrorTable(code).entry(code)} {
    /*
     * Implicit, unlike the Google default, because a code of a group is an
     * error and nothing else. The default template argument takes it out of
     * overload resolution for any other type.
     */
  }

  /*! \brief Returns the group the error comes from, read from flash. */
  ErrorGroup group() const {
    return ErrorGroup{
        static_cast<char const*>(pgm_read_ptr(&entry_->group_name))};
  }

  /*! \brief Returns the code within the group, read from flash. */
  uint8_t code() const { return pgm_read_byte(&entry_->code); }

  /*!
   * \brief Returns the text of the error, from flash.
   *
   * \return The text, or an empty text if the texts of its group are off or
   *         have none for the code; see UseMessages().
   */
  __FlashStringHelper const* Message() const;

  /*!
   * \brief Prints the group and the text, as `bus: nack`.
   *
   * If the texts of the group are off, it prints the code instead,
   * as `bus: 0`.
   *
   * \param[out] out Where to print, such as `Serial`.
   * \return The number of chars printed, as Print::print() returns.
   */
  size_t PrintTo(Print& out) const;

  /*!
   * \brief Returns whether `a` and `b` are the same error, the same entry.
   *
   * A code converts on either side, as in `error == FontError::kNullText`.
   *
   * \param[in] a An error.
   * \param[in] b Another error.
   */
  friend bool operator==(Error const& a, Error const& b) {
    // A hidden friend: found only through an Error, and with the implicit
    // conversion above on either side.
    return a.entry_ == b.entry_;
  }

  /*!
   * \brief Returns whether `a` and `b` differ in group or code.
   *
   * \param[in] a An error.
   * \param[in] b Another error.
   */
  friend bool operator!=(Error const& a, Error const& b) { return !(a == b); }

 private:
  /*
   * The address of an entry rather than the address of the name and a code:
   * 2 bytes, so that avr-gcc returns an Error, a Status and a Result<void> in
   * registers, and a 3-byte one through a stack frame; see issue #99. The
   * linker still makes it unique, as it did the name.
   */
  ErrorEntry const* entry_;
};

}  // namespace utl

#endif  // UTL_SRC_UTL_ERROR_H_
