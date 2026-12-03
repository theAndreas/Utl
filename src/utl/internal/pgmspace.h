// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*!
 * \file
 * \brief `PROGMEM` and the functions that read flash, from the header the core
 *        keeps them in; not part of the API.
 */

#ifndef UTL_SRC_UTL_INTERNAL_PGMSPACE_H_
#define UTL_SRC_UTL_INTERNAL_PGMSPACE_H_

/*
 * avr-libc keeps them in avr/pgmspace.h, and a core of another architecture
 * either copies that header under its name, as arduino-pico does, or keeps
 * its own as pgmspace.h, as arduino-esp32 does. Asked for by the first name
 * alone, utl did not build on the second. Not <Arduino.h>, which brings either
 * on every core: a header includes the one that declares what it uses, and
 * the mock of the tests keeps the two apart.
 */
#if __has_include(<avr/pgmspace.h>)
#include <avr/pgmspace.h>  // IWYU pragma: export
#else
#include <pgmspace.h>  // IWYU pragma: export
#endif

#endif  // UTL_SRC_UTL_INTERNAL_PGMSPACE_H_
