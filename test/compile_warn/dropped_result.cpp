// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * The result of a function that UTL_NODISCARD marks, dropped: a warning, as
 * nobody learns whether the call did what it was asked.
 */

// Expected: ignoring return

#include <utl/attributes.h>

UTL_NODISCARD bool Send();

void Case() { Send(); }
