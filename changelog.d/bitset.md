minor

`bitset`, `std::bitset` for the AVR: a row of N bits kept in bytes, as many as a sketch needs,
for a set of flags that outgrows an integer.

- **`bitset`:** each bit is read and written by its position through `[]`, unchecked, or `test()`,
  which returns a `Result` with `IndexError::kOutOfRange` beyond N. `set()`, `reset()`,
  `count()`, `all()`, `any()`, `none()`, `~`, `==` and `!=` are the standard's. It takes
  (N + 7) / 8 bytes, needs no alignment and is trivially copyable, so that a struct of settings
  holds it without padding and stores it byte by byte; the AVR shifts no more than a byte for a
  bit. A constant is made by the compiler, as `~utl::bitset<N>{1}`, every bit but bit 0.
