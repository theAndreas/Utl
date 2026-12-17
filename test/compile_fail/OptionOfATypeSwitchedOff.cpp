// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// A table of options that names a type whose switch of config.h is 0, which
// ReadOptions() could not read.
//
// Expected: (is not a member of|no member named).*OptionType

#include <utl/command/option.h>

void Case() {
  utl::Option const option{'N', utl::OptionType::kInt8};
  static_cast<void>(option);
}
