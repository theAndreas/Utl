// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * All of utl, compiled against a core that has pgmspace.h and no
 * avr/pgmspace.h, as arduino-esp32: what CMakeLists.txt builds of it fails
 * where a header asks for avr/pgmspace.h by that name.
 */

#include <Utl.h>  // IWYU pragma: keep
