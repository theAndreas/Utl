patch

A sketch links whatever the order of its includes, where another library calls a function of Utl.

- **Fixed:** where a sketch included `<Utl.h>` before a library that calls `Sine()`, `Xorshift32`,
  `DecodeUtf8()` or another function of Utl's sources, the linker ended with an undefined reference
  to it. Utl is no longer linked as an archive (`dot_a_linkage`).
- **Changed:** with `UTL_CHECK_ACCESS` at 1, a sketch with a `ReportMisuse()` of its own links
  `Serial` as well, about 900 bytes of flash and 175 of RAM on the Uno. At 0, the default, nothing
  changes.
