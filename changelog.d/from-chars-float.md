minor

`from_chars()` reads a `float`, as `std::from_chars()` does in its general format.

- **A float from text:** a minus, digits with a point and an exponent, read strictly, no further
  than the end given, and rounded by the C library's `strtof()` (its `strtod()` on the AVR, where
  a `double` is a `float`). A number beyond a float, or one that rounds to 0, is
  `CharconvError::kOutOfRange`, the value left as it was; a subnormal one is read. No `double`,
  `inf`, `nan` or hexadecimal. On the AVR the first call links the soft-float routines, some
  2 KiB of flash.
