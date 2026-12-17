// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*!
 * \file
 * \brief The errors of the protocol of commands, by the codes they are sent as.
 */

#ifndef UTL_SRC_UTL_COMMAND_COMMAND_ERROR_H_
#define UTL_SRC_UTL_COMMAND_COMMAND_ERROR_H_

#include <stdint.h>

namespace utl {

/*!
 * \brief An error of the protocol of commands, by the code it is sent as.
 *
 * CommandAnswer::PrintError() sends it as `Error=` and its code, `Error=4`,
 * with `:` and the short name of the option it is of where it has one,
 * `Error=4:A`. The codes are part of the protocol, which the program on the
 * other end reads: they do not change. An application numbers its own errors
 * from kFirstOwnCommandError on.
 *
 * Code 0 is no error, which a command that carries something out answers with,
 * `Error=0`, so that the other end knows it was.
 */
enum class CommandError : uint8_t {
  kNone = 0,           /*!< No error: the command was carried out. */
  kLineTooLong = 1,    /*!< A line longer than its CommandReader holds. */
  kUnknownCommand = 2, /*!< A line that names no command. */
  kUnknownOption = 3,  /*!< An option the table of the command does not hold. */
  kOutOfRange = 4,     /*!< A number beyond the range of its option. */
  kNoValue = 5,        /*!< An option of a number without a digit. */
};

/*! \brief The first code of an application's own errors. */
constexpr uint8_t kFirstOwnCommandError{6u};

}  // namespace utl

#endif  // UTL_SRC_UTL_COMMAND_COMMAND_ERROR_H_
