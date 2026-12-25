// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*!
 * \file
 * \brief DecodeUtf8(), which reads a code point of a UTF-8 text in flash or in
 *        RAM, for which the standard library has no function.
 */

#ifndef UTL_SRC_UTL_UTF8_H_
#define UTL_SRC_UTL_UTF8_H_

#include <stddef.h>
#include <stdint.h>

#include "utl/flash_string_view.h"
#include "utl/string_view.h"

namespace utl {

/*!
 * \brief What DecodeUtf8() gives for bytes that are no UTF-8, U+FFFD, the
 *        replacement character of Unicode.
 */
constexpr uint32_t kReplacementCharacter{0xFFFDu};

/*!
 * \brief Decodes the code point that starts at `position` of `text`, and moves
 *        `position` past it.
 *
 * For a font or a display that takes a text char by char, where a euro sign is
 * three bytes:
 *
 * \code{.cpp}
 * utl::flash_string_view const text{F("5 \xE2\x82\xAC")};
 * size_t position{0u};
 * while (position < text.size()) {
 *   DrawGlyph(utl::DecodeUtf8(text, position));
 * }
 * \endcode
 *
 * Bytes that are no UTF-8, as a continuation without its lead, a sequence the
 * view cuts, an overlong form, a surrogate or a code point beyond U+10FFFF,
 * give kReplacementCharacter and move on by one byte, so that the next is
 * read on its own and the loop ends whatever the text holds.
 *
 * \param[in] text The text, in flash.
 * \param[in,out] position Where the code point starts, in bytes; then where the
 *                         next one does.
 * \return The code point, or kReplacementCharacter.
 * \pre `position` lies below `text.size()`.
 */
uint32_t DecodeUtf8(flash_string_view text, size_t& position);

/*!
 * \brief Decodes a code point of a text in RAM, as DecodeUtf8() of one in
 *        flash.
 *
 * \param[in] text The text, in RAM.
 * \param[in,out] position Where the code point starts, in bytes; then where the
 *                         next one does.
 * \return The code point, or kReplacementCharacter.
 * \pre `position` lies below `text.size()`.
 */
uint32_t DecodeUtf8(string_view text, size_t& position);

}  // namespace utl

#endif  // UTL_SRC_UTL_UTF8_H_
