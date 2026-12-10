minor

`from_chars()` of a pointer pair returns where it stopped with its error, as the standard does.

- **Changed:** `from_chars()` of a pointer pair, for an integer and for a `float`, returns a
  `from_chars_result`, as `std::from_chars()` returns one: `ptr`, where it stopped, and `ec`, a
  `Status` in place of `std::errc`. On `CharconvError::kOutOfRange`, `ptr` lies behind the whole
  number, its exponent included, so that a parser goes on behind it without skipping the digits
  itself; on `kInvalidArgument` it is the first char. A caller that read `IsOk()`, `value()` or
  `status()` of the `Result` reads `ec.IsOk()`, `ptr` and `ec` now, and one that chained `Map()`,
  `AndThen()` or `ValueOr()` on it tests `ec` itself. `from_chars<T>()` of a
  `string_view` still returns a `Result` and leaves the view as it was on an error.
