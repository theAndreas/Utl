minor

`Min()` and `Max()`, the lesser and the greater of two values, as `std::min()` and `std::max()`,
for a sketch that would otherwise use the AVR core's macros `min()` and `max()`, which evaluate
an argument twice, or write a condition that assigns.

- **New:** `utl::Min()` and `utl::Max()` in `<utl/min_max.h>`. Named so that the core's macros
  do not expand them, and returning a copy, where the standard's return a reference that
  dangles once a temporary passed for it is gone.
