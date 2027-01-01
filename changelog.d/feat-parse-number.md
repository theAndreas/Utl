minor

A text that is to hold a number and nothing else is read in one call.

- **`ParseNumber()`:** `utl::ParseNumber<uint8_t>("42")` in `<utl/charconv.h>` returns the number,
  an integer or a `float`, or a `CharconvError`: `kInvalidArgument` as well where anything stands
  before or behind it, which `from_chars()` leaves to its caller.
