minor

What an effect or a motor computes with, in whole numbers: the sine, pseudo-random numbers and a
division that rounds up.

- **`Sine()` and `Cosine()`:** an angle of 256 steps a turn, a result of -127 to 127, by a table
  of 65 bytes in flash; `kQuarterTurn` and `kHalfTurn` name the angles.
- **`Xorshift32`:** a generator of 4 bytes of RAM, the same numbers for a seed on every target, and
  `Below()` for those below a bound.
- **`DivideUp()`:** the quotient of two unsigned integers of one type, rounded up, with no overflow.
