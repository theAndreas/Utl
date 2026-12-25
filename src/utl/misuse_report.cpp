/*
 * Copyright 2026 Andreas Burnickl
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * The default of ReportMisuse(), which prints on Serial, in a file of its
 * own. The reference to Serial here pulls HardwareSerial0.o out of the core
 * even where a sketch's own report takes the place of the default, and
 * serialEventRun() in main() keeps Serial alive from then on: 175 bytes of RAM
 * on the Uno, with UTL_CHECK_ACCESS at 1 alone. Linked as an archive
 * (dot_a_linkage in library.properties), as MaxMatrix is, the library would
 * leave this file out; but the linker reads an archive once, in the order of
 * the sketch's includes, and would then not find what another library calls of
 * Utl where the sketch includes <Utl.h> before that library.
 */

#include "utl/config.h"  // IWYU pragma: keep

#if UTL_CHECK_ACCESS

#include "utl/misuse.h"

namespace utl {

[[gnu::weak]] void ReportMisuse(Misuse misuse) {
  PrintMisuse(Serial, misuse);
  Serial.println();
}

}  // namespace utl

#endif
