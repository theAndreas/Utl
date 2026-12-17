// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*!
 * \file
 * \brief The answer to a command: one line of its number, its errors and its
 *        fields.
 */

#ifndef UTL_SRC_UTL_COMMAND_COMMAND_ANSWER_H_
#define UTL_SRC_UTL_COMMAND_COMMAND_ANSWER_H_

#include <Arduino.h>
#include <stdint.h>

#include "utl/array.h"
#include "utl/charconv.h"
#include "utl/command/command_error.h"
#include "utl/constant_wrapper.h"
#include "utl/function_ref.h"
#include "utl/internal/charconv.h"
#include "utl/internal/type_traits.h"
#include "utl/limits.h"
#include "utl/span.h"
#include "utl/string_view.h"

namespace utl {
namespace internal {

// Print::write() of `out`, which an answer made of a Print calls each char
// through.
void WriteToPrint(Print& out, char character);

// Whether a field may hold a T: an integer other than bool and char, as a char
// in its place is most likely the name of a swapped call.
template <typename T>
struct IsFieldNumber {
  static constexpr bool kValue{IsCharconvInteger<T>::kValue &&
                               !IsSame<RemoveCv<T>, char>::kValue};
};

}  // namespace internal

/*!
 * \brief What an error comes from, beyond the command: a part of the
 *        application, by its name and its number.
 *
 * CommandAnswer::PrintError() puts it in front of the error, as `Api=3:` in
 * `Api=3:Error=6`, for a command that calls several parts and answers which
 * one failed.
 */
struct ErrorSource {
  /*! \brief The name of the kind of part, as `F("Api")`. */
  __FlashStringHelper const* name;
  /*! \brief The number of the part. */
  uint8_t number;
};

/*!
 * \brief Prints the answer to a command, one line of parts apart by a space.
 *
 * A command is answered with its number, the errors of its options as they are
 * read, and then a field for each value it holds, `<name>=<value>`; a line that
 * names no command is answered with its error alone. End() ends the line, and
 * the next part starts the next one.
 *
 * \code{.cpp}
 * utl::CommandAnswer answer{Serial};
 * answer.PrintCommand(9);
 * answer.PrintError(utl::CommandError::kOutOfRange, 'A');
 * answer.PrintField('A', level);
 * answer.End();  // 9 Error=4:A A=3
 * \endcode
 *
 * It writes each char through a function_ref, which calls no virtual
 * function of its own: a target that keeps its vtables in RAM, as the AVR
 * does, gives the answer a function and pays for none. Made of a Print, it
 * calls Print::write() through it. It keeps the function_ref and a flag, 5
 * bytes on the Uno.
 */
class CommandAnswer {
 public:
  /*!
   * \brief Makes an answer that prints to `out`.
   *
   * \param[in] out Where the answer goes, as `Serial`; it has to outlive the
   *                answer.
   */
  explicit CommandAnswer(Print& out)
      : out_{UTL_CW(&internal::WriteToPrint), out} {}

  /*!
   * \brief Makes an answer that writes each char through `put`.
   *
   * \code{.cpp}
   * void Put(char character) { Console.Write(character); }
   * utl::CommandAnswer answer{Put};
   * \endcode
   *
   * \param[in] put What takes each char of the answer, the end of the line
   *                among them: a function, or an object or a member function
   *                bound by UTL_CW() that outlives the answer. Not a lambda
   *                written as the argument, which is gone before the first
   *                char.
   */
  explicit CommandAnswer(function_ref<void(char)> put) : out_{put} {}

  /*!
   * \brief Prints the number of the command answered.
   *
   * \param[in] number The number of the command, as ReadCommand() read it.
   */
  void PrintCommand(uint8_t number);

  /*!
   * \brief Prints a field of a number, as `B=255` or `T=-40`.
   *
   * \tparam Integer An integer other than `bool` and `char`, of any width: a
   *                 `char` is most likely a name, the call swapped.
   * \param[in] name The short name of the option the value is of.
   * \param[in] value The value.
   */
  template <typename Integer, typename = internal::EnableIf<
                                  internal::IsFieldNumber<Integer>::kValue>>
  void PrintField(char name, Integer value) {
    StartField(name);
    Write(value);
  }

  /*!
   * \brief Prints a field of a number with a name of its own, as `RpcId=22`,
   *        for a value that is of no option.
   *
   * \tparam Integer An integer other than `bool` and `char`.
   * \param[in] name The name, as `F("RpcId")`.
   * \param[in] value The value.
   */
  template <typename Integer, typename = internal::EnableIf<
                                  internal::IsFieldNumber<Integer>::kValue>>
  void PrintField(__FlashStringHelper const* name, Integer value) {
    StartField(name);
    Write(value);
  }

  /*!
   * \brief Prints a field of a text, as `T=Hello`; an empty text as `T=`.
   *
   * \param[in] name The short name of the option the text is of.
   * \param[in] text The text, printed as it is.
   */
  void PrintField(char name, string_view text);

  /*!
   * \brief Deleted: the value and the name swapped, as in
   *        `PrintField(level, 'B')`.
   */
  // NOLINTNEXTLINE(bugprone-easily-swappable-parameters): FN-16, deletes it
  void PrintField(uint16_t value, char name) = delete;

  /*!
   * \brief Prints an error of the protocol, as `Error=2`, or no error,
   *        `Error=0`.
   *
   * \param[in] error The error, or CommandError::kNone.
   */
  void PrintError(CommandError error);

  /*!
   * \brief Prints an error of the protocol with the option it is of, as
   *        `Error=4:A`.
   *
   * \param[in] error The error.
   * \param[in] option The short name of the option.
   */
  void PrintError(CommandError error, char option);

  /*!
   * \brief Prints an error by its code, as `Error=6`.
   *
   * \param[in] code The code: one of the application's own, from
   *                 kFirstOwnCommandError on.
   */
  void PrintError(uint8_t code);

  /*!
   * \brief Prints an error by its code with the option it is of, as
   *        `Error=6:B`.
   *
   * \param[in] code The code: one of the application's own, from
   *                 kFirstOwnCommandError on.
   * \param[in] option The short name of the option.
   */
  void PrintError(uint8_t code, char option);

  /*!
   * \brief Deleted: the option and the code swapped, as in
   *        `PrintError('B', kTooBright)`.
   */
  // NOLINTNEXTLINE(bugprone-easily-swappable-parameters): FN-16, deletes it
  void PrintError(char option, uint8_t code) = delete;

  /*!
   * \brief Prints an error by its code with what it comes from in front, as
   *        `Api=3:Error=6`.
   *
   * \param[in] source What the error comes from.
   * \param[in] code The code: one of the application's own, from
   *                 kFirstOwnCommandError on.
   */
  void PrintError(ErrorSource source, uint8_t code);

  /*! \brief Ends the line, with CR LF as Print::println(). */
  void End();

 private:
  // A space in front of every part of a line but its first.
  void Separate();
  // The front of a field, its name and `=`, behind the separator.
  void StartField(char name);
  void StartField(__FlashStringHelper const* name);
  void Write(string_view text);
  void Write(__FlashStringHelper const* text);

  template <typename Integer>
  void Write(Integer number) {
    // The most digits an Integer has, and its minus.
    // NOLINTNEXTLINE(build/include_what_you_use): utl's, not <limits>
    array<char, numeric_limits<Integer>::digits10 + 2> digits{};
    // Cannot fail, as the buffer holds the longest an Integer is; nothing is
    // written if it did.
    Write(to_chars(span<char>{digits}, number).ValueOr(string_view{}));
  }

  function_ref<void(char)> out_;
  bool is_first_{true};
};

}  // namespace utl

#endif  // UTL_SRC_UTL_COMMAND_COMMAND_ANSWER_H_
