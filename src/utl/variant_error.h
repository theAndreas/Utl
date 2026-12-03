// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*!
 * \file
 * \brief The errors of a variant: get() of an alternative it does not hold.
 */

#ifndef UTL_SRC_UTL_VARIANT_ERROR_H_
#define UTL_SRC_UTL_VARIANT_ERROR_H_

#include <stdint.h>

#include "utl/error_group.h"
#include "utl/internal/pgmspace.h"

namespace utl {

/*! \brief What went wrong with a variant. */
enum class VariantError : uint8_t {
  /*! \brief `get()` of an alternative the variant does not hold. */
  kWrongAlternative,
};

/*!
 * \brief The name of the group, `"variant"`, in flash; its address is the
 *        group.
 *
 * A sketch that never calls `get()` of a variant does not reference it, and
 * the linker leaves it out.
 */
// NOLINTNEXTLINE(modernize-avoid-c-arrays)
extern char const kVariantErrorGroup[] PROGMEM;

/*! \brief Returns the group of a VariantError, for argument-dependent lookup.
 */
constexpr ErrorGroup GetErrorGroup(VariantError) {
  return ErrorGroup{kVariantErrorGroup};
}

/*!
 * \brief Turns on the texts of the group.
 *
 * From then on an error of the group prints in words, `variant: ...`, rather
 * than as its code. See Messages.
 */
void UseVariantMessages();

}  // namespace utl

#endif  // UTL_SRC_UTL_VARIANT_ERROR_H_
