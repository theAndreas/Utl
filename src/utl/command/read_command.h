// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*!
 * \file
 * \brief The number of a command and its options, read from its line.
 */

#ifndef UTL_SRC_UTL_COMMAND_READ_COMMAND_H_
#define UTL_SRC_UTL_COMMAND_READ_COMMAND_H_

#include <stdint.h>

#include "utl/string_view.h"

namespace utl {

/*! \brief The number of no command: of a line that names none. */
constexpr uint8_t kNoCommand{0u};

/*! \brief A command, as ReadCommand() reads it from its line. */
// NOLINTNEXTLINE(cppcoreguidelines-pro-type-member-init): T-13, see below
struct Command {
  /*
   * T-13: no initializer and no constructor, which would make it no aggregate
   * in gnu++11, and take 18 bytes more of flash on the Uno; ReadCommand()
   * makes it with both members.
   */
  /*! \brief Its number, 1 to the last, or kNoCommand. */
  uint8_t number;
  /*! \brief Its options, for ReadOptions(): a view into the line. */
  string_view options;
};

/*!
 * \brief Reads the number of the command a line names, and where its options
 *        are.
 *
 * A line names a command by its number at its start, in decimal digits,
 * leading zeros allowed: `9 -A3`, `009 -A3`. What follows the digits up to the
 * first space is not read, so `9x -A3` is command 9 as well. The options are
 * the rest of the line from its first space on, the space included; a line
 * without a space has none.
 *
 * \code{.cpp}
 * utl::Command const command{utl::ReadCommand(reader.line(), kLastCommand)};
 * switch (command.number) {
 *   case 9:
 *     HandleBrightness(command.options, answer);
 *     break;
 *   default:
 *     answer.PrintError(utl::CommandError::kUnknownCommand);
 *     break;
 * }
 * \endcode
 *
 * \param[in] line The line, as CommandReader::line() gives it.
 * \param[in] last_number The number of the last command, up to 255.
 * \return The command: kNoCommand for a line that does not start with a digit,
 *         for 0, and for a number beyond `last_number`, however many digits it
 *         has.
 */
Command ReadCommand(string_view line, uint8_t last_number);

}  // namespace utl

#endif  // UTL_SRC_UTL_COMMAND_READ_COMMAND_H_
