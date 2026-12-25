minor

A UTF-8 text read code point by code point, and a mark for a result that must not be ignored.

- **`DecodeUtf8()`:** the code point at a position of a text in flash or in RAM, which it moves
  past; what is no UTF-8 gives `kReplacementCharacter` and moves on by one byte.
- **`UTL_NODISCARD` and `Discard()`:** `[[nodiscard]]` for a function in C++11, and the call that
  drops such a result on purpose.
