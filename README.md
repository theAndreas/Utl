# Utl

A small standard library for Arduino on the AVR. avr-gcc comes without the C++ standard library;
Utl brings what a sketch or a library misses most, in the namespace `utl`: in the manner of the
standard where it has an answer, and checked where the standard leaves a call undefined.

- **[Errors](docs/errors.md)** that say what went wrong and where it came from, an error or ok in 2 bytes: `Error`,
  `Status`, `Result<T>` and `Result<void>`, with a fluent API after Rust, and groups of errors
  that any library or sketch adds without changing this one.
- **[Containers](docs/containers.md)**: `array`, `span` and `make_array`, as in the standard, and `inplace_vector`, as
  in C++26, a vector without the heap, except that what can go out of range or be full returns a
  `Result` or a `Status` rather than being undefined or throwing; and, which the standard does not
  know, `flash_span`, a span of a table in flash, and `spsc_queue`, a queue from an interrupt to
  `loop()` without turning interrupts off.
- **[`optional`](docs/values-and-callables.md#optional)**, a value or none, as in the standard, except that `value()` of an empty one
  returns a `Result` rather than throwing; also of a reference, `optional<T&>`, as in C++26.
- **[`variant`](docs/values-and-callables.md#variant)**, one value of several types, as in the standard, for a message that is one of
  several, with `Overload()` to visit it with a lambda for each.
- **[`reference_wrapper`](docs/values-and-callables.md#reference_wrapper)**, a reference that copies, as in the standard, for a member that refers to
  an object another owns.
- **[`function_ref`](docs/values-and-callables.md#function_ref)**, a reference to something to call, as in C++26, for a parameter that takes a
  function, a lambda or an object without being a template, or for a member function bound to
  its object, given with `UTL_CW()`.
- **[`inplace_function`](docs/values-and-callables.md#inplace_function)**, something to call kept inside, as `std::function` without the heap, for
  a callback that is kept, a lambda with its captures among them.
- **[Text](docs/text-and-numbers.md#text-string_view-and-flash_string_view)**: `string_view` for text in RAM, as in the standard, and `flash_string_view` for text in
  flash, `PROGMEM` or `F("...")`, which the standard does not know; the two compare with each
  other. `kNullCharacter` names the char that ends a string, which `'0'` does not.
- **[`DecodeUtf8`](docs/text-and-numbers.md#decodeutf8)**, a code point of a UTF-8 text in flash or in RAM.
- **[Numbers](docs/text-and-numbers.md#numbers-to_chars-and-from_chars)**: `to_chars` and `from_chars`, integers to text and back and a `float` from text, as
  in the standard, with a `Result` in place of `std::errc`, and each in the width of its type;
  `ParseNumber` for a text that is a number and nothing else.
- **[`numeric_limits`](docs/text-and-numbers.md#numeric_limits)**, the least and the greatest value of an arithmetic type and its digits, as
  in the standard, for a bound that each target works out for its own widths.
- **[`Min` and `Max`](docs/helpers.md#min-and-max)**, the lesser and the greater of two values, as `std::min()` and `std::max()`,
  in place of the AVR core's macros `min()` and `max()`, which evaluate an argument twice.
- **[`Clamp`](docs/helpers.md#clamp)**, a value kept within two bounds, as `std::clamp()` of C++17.
- **[`DivideUp`](docs/helpers.md#divideup)**, a division that rounds up and never overflows.
- **[`Sine` and `Cosine`](docs/text-and-numbers.md#sine-and-cosine)** in whole numbers, 256 steps a turn, by a table of 65
  bytes in flash.
- **[`Xorshift32`](docs/text-and-numbers.md#xorshift32)**, pseudo-random numbers from a seed, in 4 bytes of RAM.
- **[`all_of` and `any_of`](docs/helpers.md#all_of-and-any_of)**, whether every element of a range, or one of them, has a property, as
  in the standard, for the loop that returns at the first element it finds.
- **[`to_underlying`](docs/helpers.md#to_underlying)**, the value of an enum as the type that holds it, as in C++23, for the number
  of an `enum class` without a cast that names the type.
- **[`is_base_of`](docs/helpers.md#is_base_of)**, whether a class is a base of another, as in the standard, for a base of the
  curiously recurring template pattern that asserts it is given the class that inherits it.
- **[`is_same`, `is_default_constructible` and `conjunction`](docs/helpers.md#is_same-is_default_constructible-and-conjunction)**,
  as in the standard, for a template that asserts what it asks of its types.
- **[`UTL_NODISCARD` and `Discard`](docs/helpers.md#utl_nodiscard-and-discard)**, a result that must not be ignored, and one that is
  dropped on purpose.
- **[`byte`](docs/bits.md#byte)**, a byte of raw data, as `std::byte` of C++17: the bitwise operators and no
  arithmetic, and a number only through `to_integer()`, for a register or a frame that is bits
  and not a count.
- **[`Bit`](docs/bits.md#bit)**, single bits and groups of bits of an unsigned integer: a value kept and indexed as
  `bits[3] = true`, or a register or a byte read off a bus changed through static functions.
- **[`bitset`](docs/bits.md#bitset)**, a row of bits that outgrows an integer, as in the standard, kept in bytes, so
  that the AVR never shifts more than 8 bits, and stored byte by byte in a struct of settings.
- **[Commands](docs/commands.md)** over `Serial`, which the standard does not know: a line of a number and options,
  `9 -A3 -THello`, read as it comes without waiting, its options by a table in flash, and
  answered in one line, `9 A=3 T=Hello`, for a sketch that a PC or a person sets up at run time.

## Installing

Not in the Library Manager yet. Clone it into the `libraries` folder of your sketchbook, under the
name `Utl`:

```bash
git clone https://github.com/theAndreas/Utl ~/Arduino/libraries/Utl
```

It is for the AVR boards (`architectures=avr`); it is built and checked for the Uno.

A sketch includes `<Utl.h>`, and before any header of its own that includes `<utl/...>`:
arduino-cli finds a library only by a header directly in its `src/`, going through the includes
in order, and only once it has found it does `<utl/...>` work.

## A first look

```cpp
#include <Utl.h>

// A function with nothing else to return returns a Status: ok, or an error.
utl::Status SetChar(char c) {
  if (c < ' ') {
    return FontError::kUnknownChar;  // a code of a group is an error
  }
  return utl::Status::Ok();
}

// A function with a value returns a Result: the value, or an error.
utl::Result<char> Receive(bool acknowledged) {
  if (!acknowledged) {
    return BusError::kNack;
  }
  return 'A';
}

// The first error ends the chain.
utl::Status const status{
    Receive(false).AndThen([](char c) { return SetChar(c); })};
if (status == BusError::kNack) { ... }
if (utl::Error const* error{status.error()}) {
  Serial.println(error->code());  // 0: kNack, within the group "bus"
}
status.PrintTo(Serial);  // "bus: nack", or "ok"
Serial.println();
```

[Errors](docs/errors.md) says how a group such as `FontError` is defined.

## Examples

- `Basics`: two groups, a `Status` and a `Result` chained, and the error printed on `Serial`: the
  bus in words, the font as a code, as only the bus's texts are turned on.
- `Keypad`: a code lock of four buttons on pins 8 to 11. The pin-change interrupt passes each press
  to `loop()` through a `spsc_queue`, without `cli()`; `loop()` looks its char up in a table in
  flash, a `flash_span`, keeps the last four in an `inplace_vector`, and when they match the code,
  also in flash, opens the lock through a `function_ref` bound to it with `UTL_CW()`. 2452 bytes of
  flash and 212 of RAM, little more than `Basics`.
- `Commands`: two commands over `Serial`, one that blinks the LED at a period it is given and one
  that names the board, each answering what it holds; a name too long is the sketch's own error.
- `SelfCheck`: checks the library and prints a line per check, then the number that failed.
  `tools/self_check.sh` runs it in simavr and compares with `SelfCheck.expected`. Its checks lie
  in one file per area, `check_*.cpp`; a new area is a file there and a line in `setup()`. The
  last checks the stack: `setup()` first fills the free RAM below it with a pattern, and at the
  end the stack, interrupts included, must have written over less than 320 bytes of it. It took
  202 before `from_chars()` read a float, which adds some 50 through avr-libc's `strtod()`; a
  run sees the paths the checks take, not every path there is.

## Sizes

<!-- sizes -->
| Example | Flash, ram | Flash, flash | Flash, checked | RAM, ram | RAM, flash | RAM, checked |
|---|---|---|---|---|---|---|
| Basics | 2474 | 2474 | 2474 | 196 | 178 | 196 |
| Commands | 4370 | 4370 | 4782 | 249 | 231 | 253 |
| Keypad | 2452 | 2452 | 2764 | 212 | 194 | 212 |
| SelfCheck | 26768 | 26768 | 29864 | 454 | 424 | 464 |
<!-- /sizes -->

`ram` keeps the vtables in RAM, the default of avr-gcc; `flash` puts them into flash with the
plugin of [vtables in flash](docs/vtables-in-flash.md); `checked` is `ram` with `UTL_CHECK_ACCESS`
at 1, [checked access](docs/checked-access.md). `SelfCheck` checks more in `checked`, which is
most of what it adds there. All for `arduino:avr:uno`, Arduino AVR Boards 1.8.8, built by
arduino-cli with the core's avr-gcc 7.3.0, as a sketch is built. The examples are built a second
time, by CMake with avr-gcc 14 from apt, for
[the deepest stack](docs/development.md#the-deepest-stack); no sketch gets those sizes, so the
table leaves them out.

## More

- [Checked access](docs/checked-access.md): what is misused reported before it happens, while a
  sketch is written.
- [vtables in flash](docs/vtables-in-flash.md): the core's vtables out of RAM, by a plugin of GCC.
- [Development](docs/development.md): how the library is built and checked.
- The reference, from the Doxygen blocks of `src/`: <https://theandreas.github.io/Utl/>.

## License

GPL-3.0-or-later, see `LICENSE`. The plugin in `tools/avr-flash-vtbl/` is under its own licence,
the GPL v2, in its `COPYING`.
