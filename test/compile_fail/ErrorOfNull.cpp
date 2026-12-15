// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// An Error of a null pointer, which would be the no error of an ok Status: an
// Error is the entry of a code.
//
// Expected: deleted (function|constructor)

#include <utl/error.h>

void Case() {
  utl::Error const error{nullptr};
  static_cast<void>(error);
}
