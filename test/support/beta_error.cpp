// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

#include "test/support/beta_error.h"

#include <avr/pgmspace.h>
#include <utl/array.h>
#include <utl/error_group.h>

namespace utl_test {

char const kBetaErrorGroup[] PROGMEM = "beta";

utl::ErrorTable<BetaError> const kBetaErrors PROGMEM{kBetaErrorGroup};
utl::array<utl::ErrorEntry, 3> const kBetaUnknownEntries PROGMEM{
    {{kBetaErrorGroup, 10}, {kBetaErrorGroup, 105}, {kBetaErrorGroup, 255}}};

}  // namespace utl_test
