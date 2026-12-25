// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*!
 * \file
 * \brief UTL_NODISCARD, `[[nodiscard]]` of C++17 for a build of C++11, and
 *        Discard() for a result that is dropped on purpose.
 */

#ifndef UTL_SRC_UTL_ATTRIBUTES_H_
#define UTL_SRC_UTL_ATTRIBUTES_H_

/*!
 * \def UTL_NODISCARD
 * \brief Marks a function whose result must not be ignored.
 *
 * Stands in front of the declaration: `UTL_NODISCARD int Read();`. A call that
 * drops the result is a warning.
 *
 * It is `[[nodiscard]]` where the compiler takes it, as avr-gcc 7.3 and GCC do
 * in C++11 already, GCC's `warn_unused_result` where not, and nothing where the
 * compiler has neither.
 *
 * \note For a function only: `warn_unused_result` does not work on a type, as
 *       `[[nodiscard]]` does.
 */
// What the compiler takes, not __cplusplus: warn_unused_result made code larger
// on avr-gcc, where [[nodiscard]] costs nothing (FN-10).
#ifdef __has_cpp_attribute
#if __has_cpp_attribute(nodiscard) && \
    !(defined(__clang__) && (__cplusplus < 201703L))
// Clang before C++17 takes it too, but -Wpedantic reports each use of the
// macro as an extension, in the code of the sketch.
#define UTL_NODISCARD [[nodiscard]]
#endif
#endif
#ifndef UTL_NODISCARD
#ifdef __GNUC__
#define UTL_NODISCARD __attribute__((warn_unused_result))
#else
#define UTL_NODISCARD
#endif
#endif

namespace utl {

/*!
 * \brief Drops a result that must not be ignored, where dropping it is meant.
 *
 * For a result UTL_NODISCARD marks, or a Result or an Error, which warn by
 * themselves: the call says that the drop is on purpose, and a comment beside
 * it why.
 *
 * \code{.cpp}
 * utl::Discard(Send(frame));  // sent again on the next tick
 * \endcode
 *
 * Not a cast to `void`: GCC's `warn_unused_result` warns through one and
 * clang's does not, so a cast that passes on the host fails the build for a
 * target.
 *
 * \tparam Value The type of the result.
 */
template <typename Value>
void Discard(Value const& /*value*/) noexcept {}

}  // namespace utl

#endif  // UTL_SRC_UTL_ATTRIBUTES_H_
