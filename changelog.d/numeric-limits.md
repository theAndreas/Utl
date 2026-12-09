minor

`numeric_limits`, the limits of the arithmetic types, as `std::numeric_limits`.

- **New:** `utl::numeric_limits<Number>` in `<utl/limits.h>`, of every integer type but `bool`, the
  64-bit ones on the AVR among them, of `float` and of `double`: `is_signed`, `is_integer`,
  `digits`, `digits10`, `Min()`, `Max()` and `Lowest()`, each a constant expression, and defined
  outside the class before C++17, so that one whose address is taken links in a sketch of gnu++11.
  The functions are named as `Min()` and `Max()` are, as the AVR core's macros `min()` and `max()`
  would expand the standard's names.
- **Changed:** `to_chars()` and `from_chars()` of an unscoped enum stop the build with their own
  message, as of any type that is no integer, where they converted it before.
