// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*!
 * \file
 * \brief An option of a command: its short name and the type of its argument.
 */

#ifndef UTL_SRC_UTL_COMMAND_OPTION_H_
#define UTL_SRC_UTL_COMMAND_OPTION_H_

#include <stdint.h>

#include "utl/config.h"  // IWYU pragma: keep

namespace utl {

/*!
 * \brief The type of the argument of an option.
 *
 * `kUint8`, `kUint16` and `kText` are always there. Each other is there only
 * with its switch of config.h at 1, `UTL_COMMAND_OPTION_INT8` for kInt8 and so
 * on, as each adds its reading to the flash, and a 64-bit type widens
 * OptionArgument to 8 bytes and its index; a float links the soft-float
 * routines of the C library on the AVR, some 2 KiB.
 *
 * A signed number or a float takes a minus right behind the name, `-T-40`;
 * a minus with no digit behind it starts the next option instead.
 */
enum class OptionType : uint8_t {
  // Each keeps its value whatever the switches.
  kUint8 = 0,  /*!< A number of 0 to 255, handed on as a `uint8_t`. */
  kUint16 = 1, /*!< A number of 0 to 65535, handed on as a `uint16_t`. */
  kText = 2,   /*!< A text, handed on as a `string_view` into the line. */
#if UTL_COMMAND_OPTION_CHAR
  /*!
   * The char right behind the name, handed on as a `char`: one of ASCII that
   * is printed, other than a space and `-`, as a name is.
   */
  kChar = 3,
#endif
#if UTL_COMMAND_OPTION_INT8
  kInt8 = 4, /*!< A number of -128 to 127, handed on as an `int8_t`. */
#endif
#if UTL_COMMAND_OPTION_INT16
  kInt16 = 5, /*!< A number of -32768 to 32767, handed on as an `int16_t`. */
#endif
#if UTL_COMMAND_OPTION_INT32
  kInt32 = 6, /*!< A number of 32 bits with a sign, as an `int32_t`. */
#endif
#if UTL_COMMAND_OPTION_INT64
  kInt64 = 7, /*!< A number of 64 bits with a sign, as an `int64_t`. */
#endif
#if UTL_COMMAND_OPTION_UINT32
  kUint32 = 8, /*!< A number of 32 bits, handed on as a `uint32_t`. */
#endif
#if UTL_COMMAND_OPTION_UINT64
  kUint64 = 9, /*!< A number of 64 bits, handed on as a `uint64_t`. */
#endif
#if UTL_COMMAND_OPTION_FLOAT
  /*!
   * A decimal number, with a point or an exponent, handed on as a `float`, as
   * from_chars() reads it.
   */
  kFloat = 10,
#endif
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
