# vtables in flash

utl has no virtual function and no vtable of its own. The Arduino core has: `HardwareSerial`,
whose vtable avr-gcc keeps in RAM, as it reads data with `LD` from the data space and the linker
copies all of `.rodata` into RAM at start-up.

The GCC plugin [avr-flash-vtbl](https://github.com/jcmvbkbc/avr-flash-vtbl) puts the vtables into
flash instead: it marks the vtable types `__flash`, and a virtual call then reads its function
pointer with `LPM`. A copy of it, at upstream commit `fbc6ed9`, lies in `tools/avr-flash-vtbl/`
under its own licence, the GPL v2; it is a tool of the build and links nothing into a sketch.
utl needed it while its groups were virtual; it now saves only the core's 18 bytes, and the
examples are built with it to show that utl does not depend on it.

What it saves in each example, the column `flash`, is in the README's
[sizes](../README.md#sizes).

**Every C++ file of a sketch has to be compiled with the plugin**, the Arduino core included. A
file compiled without it reads a vtable in flash from RAM and jumps anywhere; the linker does not
notice. `tools/compile_examples.sh` therefore fails when a vtable of the flash build lies in RAM.

The Arduino IDE passes no flags per sketch. To use the plugin there, add to the
`platform.local.txt` beside the `platform.txt` of the AVR core:

```text
compiler.cpp.extra_flags=-fplugin=/full/path/to/avr-flash-vtbl.so
```

A plugin loads only into the `cc1plus` it was built for: build it again after an update of the AVR
core. `make setup` builds one for each avr-gcc, `build/avr-flash-vtbl.so` for the core's and
`build/avr-flash-vtbl-cmake.so` for the one from apt.
