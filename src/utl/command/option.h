// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*!
 * \file
 * \brief An option of a command: its short name and the type of its argument.
 */

#ifndef UTL_SRC_UTL_COMMAND_OPTION_H_
#define UTL_SRC_UTL_COMMAND_OPTION_H_

#include <stdint.h>

namespace utl {

/*! \brief The type of the argument of an option. */
enum class OptionType : uint8_t {
  kUint8,  /*!< A number of 0 to 255, handed on as a `uint8_t`. */
  kUint16, /*!< A number of 0 to 65535, handed on as a `uint16_t`. */
  kText,   /*!< A text, handed on as a `string_view` into the line. */
};

/*!
 * \brief An option of a command, an entry of its table for ReadOptions().
 *
 * A command's table lies in flash, as ReadOptions() reads it through a
 * flash_span, 2 bytes an entry:
 *
 * \code{.cpp}
 * constexpr utl::array<utl::Option, 2> kTextOptions PROGMEM{
 *     {{'T', utl::OptionType::kText}, {'S', utl::OptionType::kUint16}}};
 * \endcode
 */
struct Option {
  /*!
   * \brief Its short name, the char behind the `-` that introduces it: one char
   *        of ASCII that is printed, other than a space and `-`, as
   *        ReadOptions() reads no other as a name.
   */
  char name;
  /*! \brief The type of its argument. */
  OptionType type;
};

}  // namespace utl

#endif  // UTL_SRC_UTL_COMMAND_OPTION_H_
