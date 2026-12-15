// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*!
 * \file
 * \brief The reader of the lines of commands from a Stream, as `Serial`.
 */

#ifndef UTL_SRC_UTL_COMMAND_COMMAND_READER_H_
#define UTL_SRC_UTL_COMMAND_COMMAND_READER_H_

#include <Arduino.h>
#include <stddef.h>

#include "utl/array.h"
#include "utl/span.h"
#include "utl/string_view.h"

namespace utl {

namespace internal {

// How far a line has come.
struct CommandLineState {
  size_t length{0u};
  bool is_too_long{false};
  bool is_complete{false};
  // A CR came last, not yet kept: it is dropped if the LF follows.
  bool has_carriage_return{false};
};

// Reads the bytes `in` has into `buffer`, up to the end of a line; true once
// the line has ended. A line that has ended starts the next at the next call.
bool ReadCommandLine(Stream& in, span<char> buffer, CommandLineState& state);

}  // namespace internal

/*!
 * \brief Reads a line of a command from a Stream, as it comes, without waiting
 *        for it.
 *
 * A line ends with LF, `\n`, or with CR LF, as a terminal may send it; neither
 * is part of the line, while a CR elsewhere is a char of it. Read() is called
 * from `loop()` and reads what has come so far; once it returns true, line()
 * holds the line, until the next call of Read() starts the next one.
 *
 * \code{.cpp}
 * utl::CommandReader<50> reader;
 *
 * void loop() {
 *   if (reader.Read(Serial)) {
 *     Handle(reader.line());
 *   }
 * }
 * \endcode
 *
 * It takes `Size` bytes of RAM for the line and 5 more on the Uno.
 *
 * \tparam Size The number of chars of the longest line it holds.
 */
template <size_t Size>
class CommandReader {
 public:
  static_assert(Size > 0u, "CommandReader: a line holds one char at least");

  /*!
   * \brief Reads the bytes `in` has, up to the end of a line.
   *
   * It reads no byte behind the end of a line, which is left in `in` for the
   * next call. A line longer than `Size` keeps its first `Size` chars, and
   * IsTooLong() says so; the rest is read to the end of the line and dropped.
   *
   * \param[in,out] in The Stream to read from, as `Serial`.
   * \return Whether a line has ended, which line() then holds.
   */
  bool Read(Stream& in) {
    return internal::ReadCommandLine(in, span<char>{buffer_}, state_);
  }

  /*!
   * \brief Returns the line read so far: after Read() returned true, the whole
   *        line, without its end.
   *
   * \return A view of the line in the reader, valid until the next Read().
   */
  string_view line() const& {
    return string_view{buffer_.data(), state_.length};
  }
  /*! \brief Deleted: the view would refer into a reader that is gone. */
  string_view line() const&& = delete;

  /*!
   * \brief Returns whether the line was longer than `Size`, and was cut.
   *
   * \return True if the line lost chars at its end.
   */
  bool IsTooLong() const { return state_.is_too_long; }

 private:
  array<char, Size> buffer_{};
  internal::CommandLineState state_{};
};

}  // namespace utl

#endif  // UTL_SRC_UTL_COMMAND_COMMAND_READER_H_
