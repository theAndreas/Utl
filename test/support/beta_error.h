// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// A group of errors for the tests, whose codes overlap with the other's. It
// has no texts, so its errors print their codes.

#ifndef UTL_TEST_SUPPORT_BETA_ERROR_H_
#define UTL_TEST_SUPPORT_BETA_ERROR_H_

#include <avr/pgmspace.h>
#include <stdint.h>
#include <utl/array.h>
#include <utl/error_group.h>

namespace utl_test {

enum class BetaError : uint8_t {
  kFirst,
  kCount,  // No code: the number of codes, for ErrorTable.
};

// "beta", defined in beta_error.cpp; its address is the group.
// A name in flash is a char array, declared here without its text, as only
// one file may define it.
// NOLINTNEXTLINE(modernize-avoid-c-arrays)
extern char const kBetaErrorGroup[] PROGMEM;

// The entries of the codes, defined beside the name.
extern utl::ErrorTable<BetaError> const kBetaErrors PROGMEM;

constexpr utl::ErrorTable<BetaError> const& GetErrorTable(BetaError) {
  return kBetaErrors;
}

// Codes beyond BetaError, to print as numbers: 10, 105 and 255.
extern utl::array<utl::ErrorEntry, 3> const kBetaUnknownEntries PROGMEM;

}  // namespace utl_test

#endif  // UTL_TEST_SUPPORT_BETA_ERROR_H_
