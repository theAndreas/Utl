# Changes

What changed in each version of Utl, and what a user of the library has to do to take it.
What the next version brings is in `changelog.d/`, an entry for each change, until its release
gathers them here: `make changelog`, with `VERSION=` for the first one.

## v0.15.0

A text that is to hold a number and nothing else is read in one call.

- **`ParseNumber()`:** `utl::ParseNumber<uint8_t>("42")` in `<utl/charconv.h>` returns the number,
  an integer or a `float`, or a `CharconvError`: `kInvalidArgument` as well where anything stands
  before or behind it, which `from_chars()` leaves to its caller.

## v0.14.1

A sketch links whatever the order of its includes, where another library calls a function of Utl.

- **Fixed:** where a sketch included `<Utl.h>` before a library that calls `Sine()`, `Xorshift32`,
  `DecodeUtf8()` or another function of Utl's sources, the linker ended with an undefined reference
  to it. Utl is no longer linked as an archive (`dot_a_linkage`).
- **Changed:** with `UTL_CHECK_ACCESS` at 1, a sketch with a `ReportMisuse()` of its own links
  `Serial` as well, about 900 bytes of flash and 175 of RAM on the Uno. At 0, the default, nothing
  changes.

## v0.14.0

Helpers that LedCube wrote first and others can use: a value kept within two bounds, the sine and
pseudo-random numbers in whole numbers, a division that rounds up, a UTF-8 text read code point by
code point, three more of the standard's traits, and a mark for a result that must not be ignored.

- **`Clamp()`:** `utl::Clamp(value, least, most)`, `std::clamp()` of C++17, named and returning a
  copy as `Min()` and `Max()` do.
- **Traits:** `is_same`, `is_default_constructible` and `conjunction` in `<utl/type_traits.h>`,
  each with the member `value`, as `is_base_of`.
- **`Sine()` and `Cosine()`:** an angle of 256 steps a turn, a result of -127 to 127, by a table
  of 65 bytes in flash; `kQuarterTurn` and `kHalfTurn` name the angles.
- **`Xorshift32`:** a generator of 4 bytes of RAM, the same numbers for a seed on every target, and
  `Below()` for those below a bound.
- **`DivideUp()`:** the quotient of two unsigned integers of one type, rounded up, with no overflow.
- **`DecodeUtf8()`:** the code point at a position of a text in flash or in RAM, which it moves
  past; what is no UTF-8 gives `kReplacementCharacter` and moves on by one byte.
- **`UTL_NODISCARD` and `Discard()`:** `[[nodiscard]]` for a function in C++11, and the call that
  drops such a result on purpose.

## v0.13.3

The .zip of a release holds the guides in `docs/` as well, so that the README's links to them
lead somewhere after "Add .ZIP Library".

- **Fixed:** the .zip of v0.13.2 left out `docs/`, and each of the README's links to a guide
  ended at a file that was not there.

## v0.13.2

The README is short now: what Utl brings, how to install it, a first look and the examples. The
guide to each part lies in `docs/`, one page per area, linked from the README and published with
the reference, the dev container's README among its pages; and the link to MaxMatrix' document
on error handling leads where it lies now.

- **Changed:** the sections of the README moved, word for word, into `docs/errors.md`,
  `docs/containers.md`, `docs/values-and-callables.md`, `docs/text-and-numbers.md`,
  `docs/helpers.md`, `docs/bits.md`, `docs/commands.md`, `docs/checked-access.md`,
  `docs/vtables-in-flash.md` and `docs/development.md`.
- **Fixed:** in the reference, the dev container's README came out as the documentation of its
  folder, titled ".devcontainer Directory Reference" among the files, and the link to it from
  `docs/development.md` ended there.
- **Fixed:** the link to the variant "by its address" in `docs/errors.md` ended in a 404, as
  MaxMatrix moved the document to `docs/error-handling.md`.

## v0.13.1

ReadOptions() counts the digits behind a minus of an unsigned option itself, rather than by
from_chars(), which takes less flash.

- **Commands:** the answers are the same. An image that reads options takes up to some 50 bytes
  less flash on the AVR: 86 in the SelfCheck example, none in Commands, 48 in a firmware with
  options of uint8_t and uint16_t.

## v0.13.0

A `CommandAnswer` can be made of a function, which takes each char of the answer, so that an
answer calls no virtual function of its own: a firmware on the AVR, whose port has none, adds no
vtable to its RAM for it.

A `CommandAnswer` prints what a firmware's answers hold beyond the options of a command: a field
of any integer, one with a name of its own, no error, and an error with the part it comes from.

An option of a command takes further types, each behind a switch of `config.h` that is 0 by
default, so that a sketch pays only for those it reads.

- **An answer made of a function:** `utl::CommandAnswer answer{Put}` writes each char of the line
  through `Put`, its end of CR LF among them, and its numbers by `to_chars()`. One made of a
  `Print`, as `Serial`, answers as before, through its `write()`.
- **Fields of any integer:** a field of an integer of any width, signed or not, as `T=-40`, where
  it took a `uint16_t` before; a `char` in the place of the value does not compile.
- **A field with a name of its own:** `PrintField(F("RpcId"), id)` prints `RpcId=22`, for a value
  that is of no option.
- **No error:** `CommandError::kNone`, code 0, prints `Error=0`, for a command that carries
  something out.
- **An error with its source:** `PrintError(utl::ErrorSource{F("Api"), 3}, code)` prints
  `Api=3:Error=6`, for a command that calls several parts and answers which one failed.
- **More types of an option:** a char, the signed integers of 8 to 64 bits, `uint32_t`,
  `uint64_t` and a float, with `UTL_COMMAND_OPTION_CHAR`, `_INT8`, `_INT16`, `_INT32`, `_INT64`,
  `_UINT32`, `_UINT64` and `_FLOAT` at 1. A signed number or a float takes a minus right behind
  the name, `-T-40`; a minus with no digit behind it still starts the next option. A table that
  names a type whose switch is 0 does not compile.

## v0.12.0

`bitset`, `std::bitset` for the AVR: a row of N bits kept in bytes, as many as a sketch needs,
for a set of flags that outgrows an integer.

Commands over `Serial`: a line of a number and options, ended by LF or CR LF and read as it
comes, its options by a table in flash, and answered in one line, as the Wordclock firmware does.

A member function given to `function_ref` with `UTL_CW()` compiles on the AVR where its
class is declared as a sketch declares one, outside an unnamed namespace.

- **`bitset`:** each bit is read and written by its position through `[]`, unchecked, or `test()`,
  which returns a `Result` with `IndexError::kOutOfRange` beyond N. `set()`, `reset()`,
  `count()`, `all()`, `any()`, `none()`, `~`, `==` and `!=` are the standard's. It takes
  (N + 7) / 8 bytes, needs no alignment and is trivially copyable, so that a struct of settings
  holds it without padding and stores it byte by byte; the AVR shifts no more than a byte for a
  bit. A constant is made by the compiler, as `~utl::bitset<N>{1}`, every bit but bit 0.
- **Commands:** `CommandReader` reads a line from a `Stream` without waiting, `ReadCommand()`
  finds its number and options, `ReadOptions()` reads the options, a `uint8_t`, a `uint16_t` or
  a text, by a table of `Option`s in flash and hands each to a `function_ref`, and
  `CommandAnswer` prints the answer, `9 A=3`, with the errors of `CommandError` and a sketch's
  own, `Error=4:A`. `examples/Commands` shows two commands.
- **`function_ref` of a member function:** the check that the function given as a constant is
  not null compared its address with `nullptr` when compiling. avr-gcc, on which address 0 is
  valid, and GCC under `-fsanitize=null` cannot tell that the address of a member function of
  external linkage is not null, and stopped the build. The check no longer compares the
  address, and a null constant still stops the build.

## v0.11.0

`from_chars()` of a pointer pair returns where it stopped with its error, as the standard does.

- **Changed:** `from_chars()` of a pointer pair, for an integer and for a `float`, returns a
  `from_chars_result`, as `std::from_chars()` returns one: `ptr`, where it stopped, and `ec`, a
  `Status` in place of `std::errc`. On `CharconvError::kOutOfRange`, `ptr` lies behind the whole
  number, its exponent included, so that a parser goes on behind it without skipping the digits
  itself; on `kInvalidArgument` it is the first char. A caller that read `IsOk()`, `value()` or
  `status()` of the `Result` reads `ec.IsOk()`, `ptr` and `ec` now, and one that chained `Map()`,
  `AndThen()` or `ValueOr()` on it tests `ec` itself. `from_chars<T>()` of a
  `string_view` still returns a `Result` and leaves the view as it was on an error.

## v0.10.0

`from_chars()` reads a `float`, as `std::from_chars()` does in its general format.

- **A float from text:** a minus, digits with a point and an exponent, read strictly, no further
  than the end given, and rounded by the C library's `strtof()` (its `strtod()` on the AVR, where
  a `double` is a `float`). A number beyond a float, or one that rounds to 0, is
  `CharconvError::kOutOfRange`, the value left as it was; a subnormal one is read. No `double`,
  `inf`, `nan` or hexadecimal. On the AVR the first call links the soft-float routines, some
  2 KiB of flash.

## v0.9.0

`flash_span` reads an element into an object the caller already has.

`is_base_of`, whether a class is a base of another, as `std::is_base_of`.

`numeric_limits`, the limits of the arithmetic types, as `std::numeric_limits`.

- **New:** `flash_span::Read(index, value)`, unchecked and [checked](README.md#checked-access) as
  `[]`, and `flash_span::at(index, value)`, which returns a `Status` and leaves the object as it was
  beyond the end. For an element larger than a few bytes, a glyph of a font, they save the copy a
  returned element costs, some hundreds of bytes of flash on the AVR for the glyphs of a few fonts.
- **New:** `utl::is_base_of<Base, Derived>` in `<utl/type_traits.h>`: its `value`, a constant
  expression, defined outside the class before C++17, so that one whose address is taken links in
  a sketch of gnu++11.
- **New:** `utl::numeric_limits<Number>` in `<utl/limits.h>`, of every integer type but `bool`, the
  64-bit ones on the AVR among them, of `float` and of `double`: `is_signed`, `is_integer`,
  `digits`, `digits10`, `Min()`, `Max()` and `Lowest()`, each a constant expression, and defined
  outside the class before C++17, so that one whose address is taken links in a sketch of gnu++11.
  The functions are named as `Min()` and `Max()` are, as the AVR core's macros `min()` and `max()`
  would expand the standard's names.
- **Changed:** `to_chars()` and `from_chars()` of an unscoped enum stop the build with their own
  message, as of any type that is no integer, where they converted it before.

## v0.8.0

`all_of()` and `any_of()`, whether every element of a range, or one of them, has a property, as
`std::all_of()` and `std::any_of()`, for a loop that returns at the first element it finds.

- **New:** `utl::all_of()` and `utl::any_of()` in `<utl/all_any_of.h>`, over two iterators and a
  function, lambda or object to call. `constexpr` where the build is C++14 or later; in a sketch
  of gnu++11 a plain function, as a `constexpr` loop needs C++14.

## v0.7.0

`Min()` and `Max()`, the lesser and the greater of two values, as `std::min()` and `std::max()`,
for a sketch that would otherwise use the AVR core's macros `min()` and `max()`, which evaluate
an argument twice, or write a condition that assigns.

- **New:** `utl::Min()` and `utl::Max()` in `<utl/min_max.h>`. Named so that the core's macros
  do not expand them, and returning a copy, where the standard's return a reference that
  dangles once a temporary passed for it is gone.

## v0.6.1

`flash_span` reads an element of one, two or four bytes without a warning by GCC where the
element's class is not trivial or has private members.

- **Fixed:** an element of such a width whose class has a constructor of its own, or private
  members, made GCC's `-Wclass-memaccess` warn at the read, an error in a build with warnings as
  errors. Such a class is trivially copyable all the same, and is read as before.

## v0.6.0

`byte`, a byte of raw data, as `std::byte` of C++17: a register, a byte of a frame or off a
bus, which takes the bitwise operators and no arithmetic, and converts to a number only through
`to_integer()`. A sketch that writes `using namespace utl;` and uses Arduino's `byte` has two
of the name now: it writes `::byte` for Arduino's, or names what it takes of Utl one by one.

- **New:** `utl::byte` with `to_integer()` and the operators `|`, `&`, `^`, `~`, `<<`, `>>` and
  their assignments, in `<utl/byte.h>`. Made of an integer by a `static_cast`, as braces take
  one only from C++17 on; the assignments are not `constexpr`, as C++11 allows none.
  It may alias an object of any type, as `std::byte` does.

## v0.5.0

The versions up to this one have no entry here: what each brought is in its release notes on
GitHub, a list of the pull requests it merged.
