// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*!
 * \file
 * \brief The options of a command, read by its table of options.
 */

#ifndef UTL_SRC_UTL_COMMAND_READ_OPTIONS_H_
#define UTL_SRC_UTL_COMMAND_READ_OPTIONS_H_

#include <stdint.h>

#include "utl/command/command_answer.h"
#include "utl/command/option.h"
#include "utl/config.h"  // IWYU pragma: keep
#include "utl/flash_span.h"
#include "utl/function_ref.h"
#include "utl/string_view.h"
#include "utl/variant.h"

namespace utl {

/*! \brief An option that was read: its short name and its argument. */
// NOLINTNEXTLINE(cppcoreguidelines-pro-type-member-init): T-13, see below
struct OptionArgument {
  /*
   * T-13: no initializer and no constructor, which would make it no aggregate
   * in gnu++11, and take 18 bytes more of flash on the Uno; ReadOptions()
   * makes it with both members.
   */
  /*! \brief The short name of the option. */
  char name;
  /*!
   * \brief The argument, of the type the table names for the option: a
   *        `string_view` into the line for OptionType::kText; the other types
   *        only with their switches on.
   */
  variant<uint8_t, uint16_t, string_view
#if UTL_COMMAND_OPTION_CHAR
          ,
          char
#endif
#if UTL_COMMAND_OPTION_INT8
          ,
          int8_t
#endif
#if UTL_COMMAND_OPTION_INT16
          ,
          int16_t
#endif
#if UTL_COMMAND_OPTION_INT32
          ,
          int32_t
#endif
#if UTL_COMMAND_OPTION_INT64
          ,
          int64_t
#endif
#if UTL_COMMAND_OPTION_UINT32
          ,
          uint32_t
#endif
#if UTL_COMMAND_OPTION_UINT64
          ,
          uint64_t
#endif
#if UTL_COMMAND_OPTION_FLOAT
          ,
          float
#endif
          >
      value;
};

/*! \brief What takes each option that was read. */
using OptionHandler = function_ref<void(OptionArgument const&)>;

/*!
 * \brief Reads the options of a command by its table, answers each it cannot
 *        read, and hands the others to `handler`, in the order they stand in.
 *
 * An option is a `-`, its short name, and its argument right behind it:
 * `-A3`, `-THello`. The name is one char of ASCII that is printed, other than
 * a space and `-`. A space between options is customary, not needed: `-A3-M1`
 * reads both. Whatever stands outside an option is skipped, a `-` before any
 * other char among it: `- -A3` and `--A3` read `-A3`.
 *
 * - **A number** is its decimal digits, read as from_chars() reads them: no
 *   space and no plus in front, and a minus only for a signed type or a float.
 *   It ends at the first char that is no part of it, and what follows it up to
 *   the next `-` is skipped. A minus with no digit behind it starts the next
 *   option.
 * - **A char**, OptionType::kChar, is the one right behind the name; what
 *   follows it up to the next `-` is skipped.
 * - **A text**, OptionType::kText, runs up to the next `-` or the end, without
 *   the spaces in front of them; so it can hold no `-`, and keeps the spaces
 *   at its start. It may be empty, as in `-T-A3`.
 *
 * An option that cannot be read is answered at once, in the middle of the
 * answer, and not handed on, so that what it was to set stays as it was; the
 * options behind it are still read:
 *
 * - CommandError::kUnknownOption for a short name the table does not hold, or
 *   holds with a type that OptionType does not name: `-X3` answers
 *   `Error=3:X`, and the reading goes on right behind the `X`.
 * - CommandError::kNoValue for a number without a digit: `-A`, `-A x`, `-A+3`;
 *   or a char option without its char: `-C`, `-C -A3`.
 * - CommandError::kOutOfRange for a number beyond its type, a negative one
 *   of an unsigned type among them: `-A256`, `-A-1`.
 *
 * \code{.cpp}
 * constexpr utl::array<utl::Option, 1> kBrightnessOptions PROGMEM{
 *     {{'B', utl::OptionType::kUint8}}};
 *
 * void HandleBrightness(utl::string_view options,
 *                       utl::CommandAnswer& answer) {
 *   utl::ReadOptions(options, kBrightnessOptions,
 *                    [](utl::OptionArgument const& option) {
 *                      SetBrightness(*option.value.get_if<uint8_t>());
 *                    },
 *                    answer);
 *   answer.PrintField('B', GetBrightness());
 * }
 * \endcode
 *
 * \param[in] options The options, as ReadCommand() finds them in a line.
 * \param[in] table The options of the command, in flash.
 * \param[in] handler What takes each option that was read; its argument, and a
 *                    text in it, are valid during the call.
 * \param[in,out] answer The answer to the command, which takes the errors.
 */
void ReadOptions(string_view options, flash_span<Option> table,
                 OptionHandler handler, CommandAnswer& answer);

}  // namespace utl

#endif  // UTL_SRC_UTL_COMMAND_READ_OPTIONS_H_
