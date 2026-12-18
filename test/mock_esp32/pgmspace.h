// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * The access to flash of a core that keeps it as pgmspace.h at the top of its
 * include path and has no avr/pgmspace.h: the part utl uses of arduino-esp32's
 * cores/esp32/pgmspace.h, written as that header writes it. Macros rather than
 * avr-libc's functions, so that utl is compiled against what that core gives:
 * pgm_read_dword() an unsigned long, pgm_read_ptr() a void*, memcpy_P()
 * memcpy() itself, and no <string.h> included for it. Hence the NOLINTs of
 * cppcoreguidelines-macro-usage, readability-identifier-naming and runtime/int
 * below: the core's macros, by the core's names and types.
 */

#ifndef UTL_TEST_MOCK_ESP32_PGMSPACE_H_
#define UTL_TEST_MOCK_ESP32_PGMSPACE_H_

#define PROGMEM
#define PGM_P const char*

// NOLINTNEXTLINE(cppcoreguidelines-macro-usage, readability-identifier-naming)
#define pgm_read_byte(addr) (*(const unsigned char*)(addr))
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage, readability-identifier-naming)
#define pgm_read_word(addr)                                    \
  ({                                                           \
    typeof(addr) _addr = (addr);                               \
    *(const unsigned short*)(_addr); /* NOLINT(runtime/int) */ \
  })
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage, readability-identifier-naming)
#define pgm_read_dword(addr)                                  \
  ({                                                          \
    typeof(addr) _addr = (addr);                              \
    *(const unsigned long*)(_addr); /* NOLINT(runtime/int) */ \
  })
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage, readability-identifier-naming)
#define pgm_read_ptr(addr)       \
  ({                             \
    typeof(addr) _addr = (addr); \
    *(void* const*)(_addr);      \
  })

#define memcmp_P memcmp  // NOLINT(readability-identifier-naming)
#define memcpy_P memcpy  // NOLINT(readability-identifier-naming)
#define strlen_P strlen  // NOLINT(readability-identifier-naming)

#endif  // UTL_TEST_MOCK_ESP32_PGMSPACE_H_
