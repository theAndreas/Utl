// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * The part of the Arduino core that utl uses, for a core that keeps its
 * access to flash in pgmspace.h, as arduino-esp32 does: the mock of test/mock/,
 * without avr/pgmspace.h on the include path.
 */

#ifndef UTL_TEST_MOCK_ESP32_ARDUINO_H_
#define UTL_TEST_MOCK_ESP32_ARDUINO_H_

#include "test/mock/Arduino.h"  // IWYU pragma: export

#endif  // UTL_TEST_MOCK_ESP32_ARDUINO_H_
