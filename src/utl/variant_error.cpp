// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

#include "utl/variant_error.h"

#include "utl/array.h"
#include "utl/error_group.h"
#include "utl/internal/pgmspace.h"
#include "utl/messages.h"

namespace utl {

// The name of the group, declared in variant_error.h without its text, as only
// one file may define it: a name in flash is a char array.
char const kVariantErrorGroup[] PROGMEM = "variant";

ErrorTable<VariantError> const kVariantErrors PROGMEM{kVariantErrorGroup};

namespace {

char const kWrongAlternativeText[] PROGMEM = "wrong alternative";

// In the order of VariantError.
constexpr auto kMessages PROGMEM{make_array(kWrongAlternativeText)};

}  // namespace

void UseVariantMessages() {
  // The group by its name, a constant: a static whose initializer calls a
  // function would be initialized at run time, with a guard.
  static Messages messages{ErrorGroup{kVariantErrorGroup}, kMessages};
  UseMessages(messages);
}

}  // namespace utl
