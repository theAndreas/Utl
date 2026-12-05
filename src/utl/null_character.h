// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*!
 * \file
 * \brief The char that ends a string, by its name.
 */

#ifndef UTL_SRC_UTL_NULL_CHARACTER_H_
#define UTL_SRC_UTL_NULL_CHARACTER_H_

namespace utl {

/*!
 * \brief The char that ends a string, `'\0'`.
 *
 * A name rather than the literal, because the literal is one character away
 * from `'0'`, the digit, which compiles as well and ends nothing:
 *
 * \code{.cpp}
 * text[length] = utl::kNullCharacter;
 * \endcode
 */
constexpr char kNullCharacter{'\0'};

}  // namespace utl

#endif  // UTL_SRC_UTL_NULL_CHARACTER_H_
