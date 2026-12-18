# Bits

## byte

```cpp
utl::byte const status{static_cast<utl::byte>(Wire.read())};
bool const ready{(status & kReady) != utl::byte{}};
uint8_t const count{utl::to_integer<uint8_t>(status >> 4)};  // a number again
```

`byte` (`byte.h`) is C++17's `std::byte`: a byte of raw data, a register or a byte of a frame,
that takes `|`, `&`, `^`, `~`, `<<`, `>>` and their assignments, no arithmetic, and becomes a
number only through `to_integer()`. Like the standard's, it may alias an object of any type.
Two differences: it is made of an integer by a `static_cast` only, as braces take one from C++17
on, and the assignments are not `constexpr`, which C++11 does not allow. Arduino's `byte`, a
`uint8_t`, is another type: a sketch that writes `using namespace utl;` has two of the name and
writes `::byte` or `utl::byte`.

## Bit

```cpp
utl::Bit<uint8_t> row;  // a row of eight LEDs
row[3] = true;          // row.value() is 0x08
row[0] = row[3];        // copies the bit

// Bits 4 and 5 of a byte read from a sensor, as 0 to 3.
uint8_t const mode{utl::Bit<uint8_t>::ReadBitGroup(reading, 0x03, 4)};

utl::Bit<uint8_t>::SetBits(DDRB, _BV(DDB5));  // pin 13 an output
```

`Bit<Integer>` (`bit.h`) is an unsigned integer read and written bit by bit, as large as the
integer, one byte for a `Bit<uint8_t>`. A value that is kept is a `Bit` and indexed like an array:
`bits[i]` reads as a `bool`, and assigning a `bool` or another bit writes through, as
`std::bitset`'s reference does. A value that is only passed through goes through the static
functions, `constexpr` all but the three for a register: `ToMask()`, `SetBit()`, `ClearBit()`,
`ToggleBit()`, `WriteBit()` and `ReadBit()` for one bit, `ReadBitGroup()` for a group in place or,
with its position, shifted down to bit 0, and `ToggleBitGroup()`, which inverts a group in place.
A register is changed in place by `SetBits()`, `ClearBits()` and `WriteBitGroup()`, each a
read-modify-write as `|=` is, and so not for a register
of flags that a 1 written clears, as `TIFR1`, nor for `PINB` and its like, where a 1 written
toggles the pin; nor atomic. A mask is as wide as the integer, or an `unsigned int` where that is
narrower, never 64 bits. A signed integer or `bool` does not compile.

## bitset

```cpp
constexpr size_t kAnimations{40};
constexpr utl::bitset<kAnimations> kAllButNone{~utl::bitset<kAnimations>{1}};

utl::bitset<kAnimations> favourites{kAllButNone};
favourites[7] = false;                         // a bit is written as Bit's is
favourites.count();                            // 38
favourites.test(kAnimations).ValueOr(false);   // false: test() returns a Result
```

`bitset<N>` (`bitset.h`) is `std::bitset`, which avr-gcc lacks: N bits, each read and written by
its position. The bit at `n` lies in byte `n / 8`, at bit `n % 8`, so that it takes (N + 7) / 8
bytes, needs no alignment and is trivially copyable: a struct of settings that holds it has no
padding for it, and is written to the EEPROM and compared byte by byte. The AVR reads and writes
a bit as a byte, never as an integer of 32 bits, however many there are.

`[]` is unchecked, unless [checked](checked-access.md), and `test()` returns a `Result` with
`IndexError::kOutOfRange` beyond N, where the standard throws. `set()`, `reset()`, `count()`,
`all()`, `any()`, `none()`, `==` and `!=` are the standard's. A constant is made by the compiler
from an integer of up to 64 bits, `bitset<N>{0x05}`, or turned by `~`, as `~bitset<N>{1}` is
every bit but bit 0: in gnu++11, `set()` and `reset()` cannot be `constexpr`. Made at run time,
the integer of 64 bits is shifted by a call into the AVR's library. The operators of two bitsets
but `==` and `!=`, the shifts, `flip()` and the conversions to an integer and to text are not
there.
