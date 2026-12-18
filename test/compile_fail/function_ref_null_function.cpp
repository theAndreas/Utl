// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * A function_ref of a function given as a constant that is a null pointer to
 * a function, without an object: known when compiling, so it stops the build
 * rather than being reported.
 */

// Expected: function_ref: the function is null

#include <utl/constant_wrapper.h>
#include <utl/function_ref.h>

constexpr void (*kNone)() = nullptr;

void Case() {
  utl::function_ref<void()> const f{UTL_CW(kNone)};
  static_cast<void>(f);
}
