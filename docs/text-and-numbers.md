# Text and numbers

## Text: string_view and flash_string_view

```cpp
// A line typed on Serial, in RAM, against keywords in flash.
utl::Status Execute(utl::string_view line) {
  if (line == F("clear")) {
    return Clear();
  }
  if (line.starts_with(F("text="))) {
    return line.substr(5).AndThen(SetText);  // the text after "text="
  }
  return CommandError::kUnknown;
}

line.find('=');  // 4 in "text=Hi", or utl::string_view::npos

utl::flash_string_view const keyword{F("text=")};
for (char const c : keyword) { ... }  // each char read from flash
```

`string_view` (`string_view.h`) is `std::string_view` for text in RAM, with its names; `at()`
and `substr()` return a `Result` where the standard throws, and `find()` returns `npos`, as "not
found" is no error. `flash_string_view` (`flash_string_view.h`) has the same names for text in
flash. On the AVR flash is an address space of its own, and a pointer into it read as one into
RAM gives whatever lies at that address in RAM; so it reads every char with `pgm_read_byte()`,
takes the type `F()` gives rather than a `char const*`, and its `operator[]` returns a char, not a
reference. Both are 4 bytes, a pointer and a size, and own nothing. `string_view` also has
`remove_prefix()`, `remove_suffix()`, `compare()` and `<`, which orders as `unsigned char`, as the
standard does; `compare()` gives an `int8_t`, -1, 0 or 1, not an `int`. `starts_with()`,
`ends_with()`, `find()` and `==` work between RAM and flash.

`kNullCharacter` (`null_character.h`) is the char that ends a string, `'\0'`, by a name: the
literal is one character away from `'0'`, the digit, which compiles as well and ends nothing.

## DecodeUtf8

```cpp
size_t position{0u};
while (position < text.size()) {
  DrawGlyph(utl::DecodeUtf8(text, position));  // moves position on
}
```

`DecodeUtf8()` (`utf8.h`) reads one code point of a UTF-8 text, a `flash_string_view` or a
`string_view`, and moves the position past it, for a font that knows more than ASCII. Bytes that
are no UTF-8, an overlong form or a surrogate among them, give `kReplacementCharacter`, U+FFFD,
and move on by one byte, so that the loop ends whatever the text holds.

## Numbers: to_chars and from_chars

```cpp
// "speed=42" typed on Serial: the number after the "=".
utl::string_view rest{line.substr(6).ValueOr("")};
utl::Result<uint8_t> const speed{utl::from_chars<uint8_t>(rest)};  // rest is "" now

// A number on a display, without Print.
utl::array<char, 6> buffer;
utl::to_chars(buffer, int16_t{-273}).Map(Show);  // "-273"
```

`to_chars()` and `from_chars()` (`charconv.h`) are `std::to_chars` and `std::from_chars` for
integers: a minus for a signed type, digits beyond 9 in either case when read and lower case when
written, bases 2 to 36. They read strictly, as the standard does: no plus, no space, no `0x`.
`to_chars()` returns a `Result`, the end of what it wrote or an error; `from_chars()` of a pointer
pair a `from_chars_result`, as the standard's, where it stopped and a `Status` in place of `std::errc`:
behind a number out of range as well, so that a parser goes on behind it, and at the first char
where no number begins. The errors are `CharconvError`s of the group `charconv`:
`kInvalidArgument`, no number where one should begin, a base not 2..36 or, for `ParseNumber()`,
anything beside the number; `kOutOfRange`, a number too large for its type; `kValueTooLarge`, a text that does not fit the buffer.
`utl::UseCharconvMessages()` turns their texts on. Beside the standard's pointer pairs,
`to_chars()` writes into a `span<char>` and gives the text as a `string_view`, and
`from_chars<T>()` reads from the front of a `string_view` and leaves it behind the number.

`ParseNumber<T>()` reads a text that is to be a number and nothing else, as a setting or an
argument of a program: `utl::ParseNumber<uint8_t>("42")` is 42, while `"42a"`, `" 42"` and an empty
text are `kInvalidArgument`. It reads what `from_chars()` reads, a `float` as well.

`from_chars()` reads a `float` as well, from a pointer pair, as the standard's general format: a
minus, digits with a point, and an exponent, `e` with a sign and digits. Again strictly: no plus,
no space, no `inf`, `nan` or hexadecimal. It checks the text itself and leaves the rounding to the
C library's `strtof()`, on a copy of the digits it has terminated, so a value is rounded as that
library rounds it: correctly by glibc, and by avr-libc's `strtod()` at times one off in the last
bit. Digits behind the twentieth significant one count only as whether they are all 0, and more
than 4999 digits between the point and the first significant one are out of range. A `double` it
does not read, as coding-style.md H-7 has none. On the AVR the first call links avr-libc's
soft-float routines, some 2 KiB of flash, which a sketch that reads no float does not link.

A number is converted in the width of its type: `to_chars()` of a `uint8_t` links an 8-bit
division only, where `Serial.print()` of one links the 32-bit division of an `unsigned long`. A
sketch that prints a `uint8_t` with it takes 1574 bytes of flash, against 1616 with
`Serial.print()`, and the same RAM. Three changes: the base is a `uint8_t`, not an `int`; an
error is a `Status` or a `Result` rather than a `std::errc`; and no floating point is written, as
a correct `to_chars()` of a `double` would not fit on an Uno, and avr-libc has `dtostrf()`.

## Sine and Cosine

```cpp
angle = static_cast<uint8_t>(angle + 1u);  // 256 steps a turn: 255 + 1 is 0
int8_t const height{utl::Sine(angle)};     // -127 to 127
```

`Sine()` and `Cosine()` (`sine.h`) are the functions of an effect or a motor that turns, without
`float`: the angle in 256ths of a turn, so that a `uint8_t` wraps around with it, and the result
times 127, rounded. They read a table of a quarter wave, 65 bytes of flash. `kQuarterTurn` and
`kHalfTurn` name the angles.

## Xorshift32

```cpp
utl::Xorshift32 generator{static_cast<uint32_t>(analogRead(A0))};
uint32_t const side{generator.Below(6u)};  // 0 to 5
```

`Xorshift32` (`xorshift32.h`) is Marsaglia's generator of pseudo-random numbers in 4 bytes of RAM,
as avr-gcc has no `<random>`: the same numbers for a seed on every target, so that a test knows
them, and an object of its own rather than the one state behind `random()`. Not for
cryptography.

## numeric_limits

```cpp
constexpr uint8_t kAnimations{12};
static_assert(kAnimations <= utl::numeric_limits<uint16_t>::digits, "a bit each");
uint16_t const most{utl::numeric_limits<uint16_t>::Max()};  // 65535
utl::numeric_limits<int>::Max();                            // 32767 on the Uno
```

`numeric_limits<Number>` (`limits.h`) is `std::numeric_limits` of an integer type of up to 64 bits,
`float` and `double`, with the members `is_signed`, `is_integer`, `digits`, `digits10`, `Min()`, `Max()` and
`Lowest()`, each a constant expression. The three functions are named as [`Min()` and
`Max()`](helpers.md#min-and-max) are, for the same reason: the AVR core's macros `min()` and `max()` would
expand `numeric_limits<int>::max()` as well. Those of an integer are worked out of its width and
sign, so an `int` has the 16 bits of the Uno there and the 32 of a host here; those of `float` and
`double` are the compiler's, and on the Uno a `double` is a `float`. It has none of the standard's
other members, and of any other type it does not compile: not of `bool`, which a sketch takes for a
number by mistake rather than meant, nor of `long double`, whose width differs most between
targets, though the standard has limits of both; nor of an enum or a class, of which the
standard's gives zeros.
