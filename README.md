# Utl

A small standard library for Arduino on the AVR. avr-gcc comes without the C++ standard library;
Utl brings what a sketch or a library misses most, in the namespace `utl`: in the manner of the
standard where it has an answer, and checked where the standard leaves a call undefined.

- **Errors** that say what went wrong and where it came from, an error or ok in 2 bytes: `Error`,
  `Status`, `Result<T>` and `Result<void>`, with a fluent API after Rust, and groups of errors
  that any library or sketch adds without changing this one.
- **Containers**: `array`, `span` and `make_array`, as in the standard, and `inplace_vector`, as
  in C++26, a vector without the heap, except that what can go out of range or be full returns a
  `Result` or a `Status` rather than being undefined or throwing; and, which the standard does not
  know, `flash_span`, a span of a table in flash, and `spsc_queue`, a queue from an interrupt to
  `loop()` without turning interrupts off.
- **`optional`**, a value or none, as in the standard, except that `value()` of an empty one
  returns a `Result` rather than throwing; also of a reference, `optional<T&>`, as in C++26.
- **`variant`**, one value of several types, as in the standard, for a message that is one of
  several, with `Overload()` to visit it with a lambda for each.
- **`reference_wrapper`**, a reference that copies, as in the standard, for a member that refers to
  an object another owns.
- **`function_ref`**, a reference to something to call, as in C++26, for a parameter that takes a
  function, a lambda or an object without being a template, or for a member function bound to
  its object, given with `UTL_CW()`.
- **`inplace_function`**, something to call kept inside, as `std::function` without the heap, for
  a callback that is kept, a lambda with its captures among them.
- **Text**: `string_view` for text in RAM, as in the standard, and `flash_string_view` for text in
  flash, `PROGMEM` or `F("...")`, which the standard does not know; the two compare with each
  other. `kNullCharacter` names the char that ends a string, which `'0'` does not.
- **Numbers**: `to_chars` and `from_chars`, integers to text and back and a `float` from text, as
  in the standard, with a `Result` in place of `std::errc`, and each in the width of its type.
- **`numeric_limits`**, the least and the greatest value of an arithmetic type and its digits, as
  in the standard, for a bound that each target works out for its own widths.
- **`Min` and `Max`**, the lesser and the greater of two values, as `std::min()` and `std::max()`,
  in place of the AVR core's macros `min()` and `max()`, which evaluate an argument twice.
- **`all_of` and `any_of`**, whether every element of a range, or one of them, has a property, as
  in the standard, for the loop that returns at the first element it finds.
- **`to_underlying`**, the value of an enum as the type that holds it, as in C++23, for the number
  of an `enum class` without a cast that names the type.
- **`is_base_of`**, whether a class is a base of another, as in the standard, for a base of the
  curiously recurring template pattern that asserts it is given the class that inherits it.
- **`byte`**, a byte of raw data, as `std::byte` of C++17: the bitwise operators and no
  arithmetic, and a number only through `to_integer()`, for a register or a frame that is bits
  and not a count.
- **`Bit`**, single bits and groups of bits of an unsigned integer: a value kept and indexed as
  `bits[3] = true`, or a register or a byte read off a bus changed through static functions.
- **`bitset`**, a row of bits that outgrows an integer, as in the standard, kept in bytes, so
  that the AVR never shifts more than 8 bits, and stored byte by byte in a struct of settings.
- **Commands** over `Serial`, which the standard does not know: a line of a number and options,
  `9 -A3 -THello`, read as it comes without waiting, its options by a table in flash, and
  answered in one line, `9 A=3 T=Hello`, for a sketch that a PC or a person sets up at run time.

## Installing

Not in the Library Manager yet. Clone it into the `libraries` folder of your sketchbook, under the
name `Utl`:

```bash
git clone https://github.com/theAndreas/Utl ~/Arduino/libraries/Utl
```

It is for the AVR boards (`architectures=avr`); it is built and checked for the Uno.

## Errors

An error is a code within a group, `font: unknown char` or `bus: nack`, and a group is identified
by its address: no one hands out group ids, and a library or a sketch adds a group of its own
without changing this one. It tries out the variant "by its address" of
[MaxMatrix' ErrorHandling.md](https://github.com/theAndreas/MaxMatrix/blob/main/docu/ErrorHandling.md).

### Using them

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

A sketch includes `<Utl.h>`, and before any header of its own that includes `<utl/...>`:
arduino-cli finds a library only by a header directly in its `src/`, going through the includes
in order, and only once it has found it does `<utl/...>` work.

### Defining a group

A group is its name, a text in flash whose address no other group has; an enum class of its codes,
which ends with `kCount`; the `ErrorTable` of their entries; a `GetErrorTable()` beside the enum;
and, for a group with texts, a table of them and a function that turns them on. From
`examples/Basics`:

```cpp
// font_error.h
enum class FontError : uint8_t {
  kUnknownChar,
  kNullText,
  kCount,  // no code: the number of codes, for the table
};

extern char const kFontErrorGroup[] PROGMEM;  // "font"; its address is the group
extern utl::ErrorTable<FontError> const kFontErrors PROGMEM;

constexpr utl::ErrorTable<FontError> const& GetErrorTable(FontError) {
  return kFontErrors;
}

void UseFontMessages();  // turns the texts on
```

```cpp
// font_error.cpp
char const kFontErrorGroup[] PROGMEM = "font";
utl::ErrorTable<FontError> const kFontErrors PROGMEM{kFontErrorGroup};  // an entry per code

char const kUnknownCharText[] PROGMEM = "unknown char";
char const kNullTextText[] PROGMEM = "null text";

// In the order of FontError.
constexpr auto kMessages PROGMEM{
    utl::make_array(kUnknownCharText, kNullTextText)};

void UseFontMessages() {
  static utl::Messages messages{utl::ErrorGroup{kFontErrorGroup}, kMessages};
  utl::UseMessages(messages);
}
```

- **The name and the table, defined in one `.cpp`**, and declared `extern` in the header. A
  `const` defined in a header gets a copy in every file that includes it, each at an address of
  its own, and errors made in different files would not compare equal. Two groups may say the same
  words; they are two groups, as their arrays are two.
- **An `Error` is the address of its entry** in the table, a name and a code: 2 bytes, which
  avr-gcc returns in registers, where the name's address and a code, 3 bytes, came back through a
  stack frame. The linker makes the address unique, as it does the name's: no one hands out
  numbers, and this library knows no group of another.
- **`kCount` ends the enum**: it is no code, but their number, and `ErrorTable` makes an entry for
  each code from it when compiled, so a code added later has one too. An enum without it does not
  compile. The table has an entry for `kCount` as well, so an `Error` of it, which nothing keeps
  from being made, prints and compares as a code of its group rather than reading beyond. A table
  costs 3 bytes of flash per code and one more entry on the Uno.
- **`static` with a constant initializer**: `Messages` names the group by its array, not through
  a function, so that it is set up when compiled; a call in the initializer would make it a static
  initialized at run time, with a guard, which costs flash and RAM.
- **`GetErrorTable()` lies beside the enum**, in its namespace, where argument-dependent lookup
  finds it. It is what lets a code convert to an `Error`; an enum without one does not.
- **The texts lie in a `constexpr` table in `PROGMEM`.** `constexpr`, so that the table is
  complete when compiled: one initialized at start-up would be written to flash, which fails
  without a word. A group has at most 255 texts, as a code is a `uint8_t`; `Messages` checks that
  when compiled.
- **Codes of different groups may overlap**: two errors are equal only if they are the same
  entry, so the same group and code.
- **A code known only at run time**, as a byte a device reports, is no `Error` of its own: an
  `Error` points to an entry in flash, and there is one only for each code of the enum. A value
  cast to the enum beyond `kCount` is the error of `kCount`. A number that should print as itself
  needs an `ErrorEntry` of its own in flash, `{kFontErrorGroup, 42}`; that is another error than
  any of the table, even of the same group and code.

### The types

One class per file in `src/utl/`:

- `Error` (`error.h`): always an error, a group and a code, as the address of its entry in flash;
  there is no `Error()`. A code of a
  group converts to it implicitly, so `Error e{FontError::kUnknownChar}` and
  `error == FontError::kUnknownChar` need no function around the code; no other type converts.
- `Status` (`status.h`): what a function returns that has nothing else to return, ok or an
  `Error`, as Rust's `Result<(), E>` or `absl::Status`. `Status::Ok()` is ok, a code or an `Error`
  converts to a `Status`, and `error()` gives the `Error` or null, so that no one gets hold
  of an `Error` that is none. Still 2 bytes: inside, ok is an `Error` with no entry, which only
  `Status` makes.
- `Result<T>` (`result.h`): a value or an `Error`, the value and a `Status` side by side rather
  than in a union; `error()` as in `Status`, and `status()` to compare or print.
- `Result<void>` (`result.h`): a `Status`, for code that is generic in `T`. It is one, by
  inheritance, and converts back; `Map()` with a function that returns nothing gives one, and
  its own `Map()` makes a value from "ok". A sketch's function returns a `Status`.
- `Result<T&>` (`result.h`): a reference to an object that lies elsewhere, or an `Error`, for a
  function that finds an object or fails, `Result<Led&> GetLed(uint8_t pin)`. A pointer and a
  `Status`, 4 bytes; `T` needs no default constructor. It binds an lvalue only, assigning one
  rebinds it, and `Map()` and the others give their function the `T&` itself. `value()` of one
  with an error is undefined, as there is no `T` to give; `ValueOr()` gives a `T&`, of the object
  or of the fallback.

Of a temporary `Result`, `value()` and `status()` give copies, so `GetRow(3).value()` and
`SetChar(c).status() == ...` hold. `error()` of a temporary `Result` or `Status` does not compile,
as its pointer would point into what is gone at the end of the statement: name it first.
- `ErrorGroup` (`error_group.h`): a group, the address of its name in flash, a value of 2 bytes that
  takes no memory of its own; no virtual function.
- `ErrorTable<Code>` and `ErrorEntry` (`error_group.h`): the entries of a group's codes, one per
  code, made when compiled; an `ErrorEntry` of its own makes an `Error` of a code the enum does not
  name.
- `Messages` (`messages.h`): the texts of a group, and `UseMessages()`, which turns them on.

The fluent functions follow Rust's `Result`, on `Status` and `Result`: `AndThen()` goes on while
there is no error, `Map()` changes the value, `OrElse()` recovers from an error and gets an
`Error` that is one, `ValueOr()` gives a fallback. None calls its function when it has nothing
to give it. A chain of three steps costs 14 bytes of flash more than the same `if`s written out,
and no RAM: the lambdas are inlined.

More of Rust's, under its names where Utl has a word of its own for them:

- `ValueOrElse(f)`, Rust's `unwrap_or_else()`: the value, or a fallback that `f` makes from the
  error, only when it is needed.
- `Inspect(f)` and `InspectError(f)`, Rust's `inspect()` and `inspect_err()`: look at the value or
  the error on its way, to print it, and pass the `Result` on as it is. `f` gets a `T const&`, as
  it looks and does not change.
- `MapError(f)`, Rust's `map_err()`: an error of a lower layer said in a group of one's own. `f`
  returns an `Error` or a code, never ok; that is what `OrElse()` is for.
- `ConsumeError(f)`, only on a `Status` and so on a `Result<void>`: calls `f` with the error, if
  there is one, and returns nothing, the end of a chain. Rust ends one with `if let` or `match`;
  a `Result<T>` has none, as it would drop the value unseen.

What the function may return is checked when compiled, with a message that says what to use
instead. A function that only looks, for `Inspect()`, `InspectError()` and `ConsumeError()`,
returns nothing, as in Rust: one that returns a `Status`, or anything else, would have it dropped
unseen. `AndThen()` wants a `Result`, a `Status` or an `optional` back, and points to `Map()` for
a plain value; `MapError()` wants an `Error` or a code, and points to `OrElse()` to recover.

```cpp
Receive(true)
    .Map([](char c) { Serial.println(c); })                         // ok: a Result<void>
    .ConsumeError([](utl::Error const& e) { e.PrintTo(Serial); });  // or the error, and done
```

`Map()` with a function that returns nothing gives a `Result<void>`, which is a `Status`:

```cpp
utl::Result<void> const printed{Receive(true).Map([](char c) { Serial.println(c); })};
```

An `Error` and a `Result<T>` are `[[nodiscard]]`: a call that returns a value and has it dropped
warns, as `[[nodiscard]]` on a type, from C++17, which avr-gcc 7 takes under gnu++11 as well. A
`Status` is not, nor `Result<void>`: a sketch drops the status of `SetText("Hi!")` as a matter of
course, and with the attribute every such call warned. A library marks a function whose status
must be looked at itself, `[[nodiscard]] utl::Status Begin();`. `static_cast<void>(Get())` drops
a value on purpose. The Arduino IDE shows the warning once "Compiler warnings" is set above "None".

### Texts

A sketch that wants an error in words turns its group's texts on, once, usually in `setup()`:

```cpp
bus::UseBusMessages();  // "bus: nack" from now on; before, "bus: 0"
```

Until then an error prints its code, `font: 0`, and `Message()` is empty; so does a code that its
group has no text for. Only a sketch that calls
a group's function links its texts, as nothing else names them: a sketch that never prints an
error, or prints only codes, pays for no text, and one that prints some groups in words pays for
those. A switch for the whole build, `UTL_ERROR_TEXTS` before, could not tell them apart, and the
Arduino IDE sets no switch of a library without `platform.local.txt`.

Before, `Name()` and `Message()` were virtual. GCC cannot drop a virtual function no one calls, so
every text of every group was linked into any sketch that made an error, printed or not; and each
group had a vtable in RAM, which only the plugin of [vtables in flash](#vtables-in-flash) moved.
Now a group is the address of its name, which lies in flash anyway, and the texts of the groups
that are on are a list through their `Messages` objects, 7 bytes of RAM each, in the sketch that
turns them on.

On the Uno, with `Basics` printing both of its groups in words: 2452 bytes of flash and 204 of RAM,
against 2376 and 208 with virtual groups, or 2378 and 174 with those and the plugin. The 76 bytes
are the search through the list and the printing of a code, which a sketch that prints an error
links whether it needs it or not. A sketch that makes errors and prints none links neither, nor
any text.

## Containers

```cpp
utl::array<uint8_t, 3> rows{{0x18, 0x3c, 0x18}};
for (uint8_t const row : rows) { ... }
rows.at(5).ValueOr(0);  // 0, as 5 lies beyond the end: at() returns a Result

// A span takes a C array, a utl::array and another span alike.
uint16_t Sum(utl::span<uint8_t const> values);
Sum(rows);
utl::span<uint8_t>{rows}.subspan(1).Map(Sum);  // a Result: subspan() can fail

constexpr auto kPins{utl::make_array(uint8_t{2}, uint8_t{3})};  // utl::array<uint8_t, 2>
constexpr auto kHeart PROGMEM{
    utl::make_array<uint8_t>(0x0C, 0x1E, 0x3C, 0x1E, 0x0C)};    // utl::array<uint8_t, 5>
```

- `array<T, N>` (`array.h`) and `span<T>` (`span.h`): `std::array`, which avr-gcc lacks, and
  `std::span` from C++20, with the STL names Google allows for an STL-like entity. What the
  standard leaves undefined or throws on beyond the end returns a `Result` with
  `IndexError::kOutOfRange` instead: `at()`, and `first()`, `last()`, `subspan()` of a span.
  `operator[]` stays unchecked, unless [checked](#checked-access). The group `IndexError` costs
  its 2 bytes only in a sketch that calls one of these, and its text only in one that calls
  `utl::UseIndexMessages()`. Of a temporary array, `[]`, `front()` and `back()` give a copy, and
  `data()` and the iterators do not compile, as what they give would be gone at the end of the
  statement; the standard lets them dangle. A span refers to what others own, and gives its
  references of a temporary span too. An array of no elements, `array<T, 0>`, is there for a table
  that a configuration leaves empty, so that code written for N compiles for none, `{{}}` and
  `make_array<T>()` of no values included; its `[]`, `front()` and `back()` do not compile, where
  the standard leaves them undefined.
- `make_array(...)` (`array.h`): an array whose type and size come from its arguments, what
  `std::array a = {...}` deduces from C++17 on. It refuses arguments that would narrow, although
  Arduino compiles with `-fpermissive -Wno-error=narrowing`.
- `make_array<T>(...)` (`array.h`): an array of `T` whose size comes from its arguments, for a
  table written in numbers, as a font or a bitmap in `PROGMEM`. It takes any number that fits a
  `T`, as `0x3C` for a `uint8_t`, and a value that does not, as 256 or -1, stops the build.

### inplace_vector

```cpp
utl::inplace_vector<uint8_t, 8> pressed;      // empty, room for 8
pressed.push_back(3);                        // a Status: ok, or IndexError::kFull
utl::inplace_vector<uint8_t, 8> pins{2, 3, 4};
pins.insert(pins.begin(), 1);                // 1, 2, 3, 4
pins.erase(pins.begin() + 1);                // 1, 3, 4
Sum(pins);                                   // a span<uint8_t const> of 3
```

`inplace_vector<T, N>` (`inplace_vector.h`) is C++26's `std::inplace_vector`: a vector of at most
`N` elements, kept inside, never on the heap. It is the room for `N` elements and a count, 1 byte
for `N` up to 255: an `inplace_vector<uint8_t, 8>` is 9 bytes. Elements are made when added and
destroyed when removed, so `T` needs no default constructor, and one of elements that are trivially
copyable is copied as its bytes. What adds an element, `push_back()`, `emplace_back()`,
`insert()`, `emplace()` and `resize()`, returns a `Status` with `IndexError::kFull` where the
standard throws `std::bad_alloc`: not a reference or an iterator, as a `Result` would warn
wherever a sketch drops it, and a `Status` does not. `insert()` puts the element at the position
given, or returns `IndexError::kOutOfRange` for one outside. `at()` returns a `Result`, as of an
array, and a span takes an `inplace_vector` as it takes an array. `pop_back()` of an empty one and
`erase()` beyond the end do nothing, [checked](#checked-access), where the standard leaves them
undefined. Of a temporary one, as of a temporary array, `[]`, `front()` and `back()` give the
element moved out, and what would point into it does not compile.

One made empty is a constant: a global one lies in `.bss` and costs no code to set up. One made of
a braced list, `{2, 3, 4}`, is set up when the sketch starts, with the list in RAM besides; a table
that never changes is cheaper as a `constexpr` array. A braced list needs `std::initializer_list`,
which avr-gcc lacks: Utl defines it where no `<initializer_list>` is found, laid out as GCC's own and
under its include guard, so that a library that brings the header keeps its own. A list of more
than `N` keeps the first `N`, [checked](#checked-access); a constant that does not fit `T` narrows,
as in the standard, which Arduino's flags let pass with a warning.

Left out are the `try_` and `unchecked_` variants, which `push_back()` covers; a constructor of `n`
elements, which `resize()` does; and `reserve()`, `shrink_to_fit()`, `swap()`, `assign()`,
`append_range()` and `<`.

### flash_span

```cpp
constexpr uint8_t kSmiley[] PROGMEM{0x3c, 0x42, 0xa5, 0x81, 0xa5, 0x99, 0x42, 0x3c};

utl::flash_span<uint8_t> const smiley(kSmiley);  // explicit: the array lies in flash
for (uint8_t const row : smiley) { ... }         // each row read from flash
smiley.at(9).ValueOr(0);                         // 0, as 9 lies beyond the end
smiley.subspan(2, 4).Map(Draw);                  // a Result: subspan() can fail
uint8_t row{0};
smiley.Read(3, row);                             // into an object of the caller's
```

`flash_span<T>` (`flash_span.h`) is a `span` of elements in flash, `PROGMEM`, as
`flash_string_view` is a `string_view` of text there: a table that never changes, a font or a
pattern, lies in flash rather than in RAM, where the Uno has 2 KB. It is a pointer and a size, 4
bytes. Each element is read with `pgm_read_byte()`, `pgm_read_word()` or `pgm_read_dword()` by its
size, or `memcpy_P()` for any other, and given as a value, not a reference, as there is nothing in
RAM to refer to; so `T` is trivially copyable, and not `const`, as nothing writes to flash anyway.
Its names are those of `span`, and `at()`, `first()`, `last()` and `subspan()` return a `Result`
as there; `[]`, `front()`, `back()` and `Read()` are [checked](#checked-access). `Read()`, and
`at()` with an object as well, copy an element into an object the caller already has, rather than
return it: for an element larger than a few bytes, a glyph of a font, the copy of a returned one
costs flash.

It is made of a C array or a `utl::array` only explicitly, `flash_span<uint8_t>{kSmiley}`, as the
type of an array does not tell where it lies: one of an array in RAM reads whatever lies in flash
at that address, and nothing stops it. Flash beyond 64 KB, which `pgm_read_byte_far()` reads on a
Mega, is left out, as Utl is for the Uno.

### spsc_queue

```cpp
utl::spsc_queue<uint8_t, 16> received;           // 16 bytes and two counts, 18 bytes

ISR(USART_RX_vect) { received.push(UDR0); }      // a Status: ok, or IndexError::kFull

void loop() {
  while (utl::optional<uint8_t> const byte{received.pop()}) {
    Handle(*byte);
  }
}
```

`spsc_queue<T, N>` (`spsc_queue.h`) carries elements from one producer to one consumer, such as an
interrupt and `loop()`, in the order added, without turning interrupts off. Each side writes a
count of its own, a byte, which the other side reads at once on the AVR: `push()` writes the
element, then its count, `pop()` reads the element, then its count, and `__atomic_signal_fence()`
keeps the compiler to that order, with no instruction of its own. The counts run on and wrap, and
an element's place is its count masked: so `N` is a power of two from 1 to 128, and all `N` places
are used. In the interrupt `push()` is a test, a store and a count, with no `cli()`.

`push()` takes the element by value, so that a register passes as it is, and returns a `Status`
with `IndexError::kFull` when full, which leaves it out; `pop()` and `front()` return an `optional`,
as empty is no error. `size()`, `empty()` and `full()` say what is now, which the other side may
change at once. `T` is trivially copyable, so that copying it in an interrupt runs no code of its
own, and has a default constructor, for the `optional`. One producer and one consumer, on one
core: two producers, or threads on cores of their own, need more than this. A global one lies in
`.bss` and costs no code to set up.

## optional

```cpp
utl::optional<uint8_t> FindRow(uint8_t value);  // returns utl::nullopt if there is none

if (utl::optional<uint8_t> const row{FindRow(0x3c)}) { Use(*row); }
FindRow(0x3c).ValueOr(0);
FindRow(0x3c).value();                         // a Result: OptionalError::kEmpty if none
FindRow(0x3c).OkOr(PanelError::kNoSuchRow);  // a Result, with an error of your own
```

`optional<T>` (`optional.h`) is `std::optional`, for "none" that is no error; a function that can
fail returns a `Result`. It keeps the standard's names, except where `Result` does the same:
`HasValue()`, `ValueOr()`, `OkOr()`, `AndThen()`, `Map()` and `OrElse()` are named as there, so
that a value or none and a value or an error read alike. The value and the flag lie side by
side, as in a `Result`, so `T` needs a default constructor; an `optional<uint8_t>` is 2 bytes.
`value()` cannot throw `bad_optional_access`, so it returns a `Result` with
`OptionalError::kEmpty`, the group `optional`; `OkOr()`, as `ok_or()` in Rust, gives your own
error instead. `AndThen()`, `Map()` and `OrElse()` are what C++23's `std::optional` calls
`and_then()`, `transform()` and `or_else()`. From Rust's `Option` it has `ValueOrElse(f)`, a
fallback made only when it is needed, `Inspect(f)`, and `Filter(predicate)`, which empties it
unless the predicate holds. Of a temporary one, `*FindRow(0x3c)` gives a copy and `->` does not
compile, as it would point into what is gone.

```cpp
utl::optional<Led&> FindLed(uint8_t pin);  // a reference, or utl::nullopt

if (utl::optional<Led&> const led{FindLed(13)}) { led->On(); }
FindLed(13).ValueOr(spare).On();  // the LED, or the spare itself, not a copy
```

`optional<T&>` is C++26's `std::optional<T&>`: a reference to an object that lies elsewhere, or
none. It is a pointer, 2 bytes, null if empty, and `T` needs no default constructor. It binds an
lvalue only, never a temporary; assigning one rebinds it, as in C++26, and never writes through
it. `*` and `->` of an empty one are undefined, as there is no `T` to give, and
[checked](#checked-access) like those of an `optional<T>`. `value()` gives a `Result<T&>`. One
change: `ValueOr()` gives a `T&`, of the object or of the fallback, which has to be an lvalue for
that reason, where C++26's `value_or()` gives a copy, which would switch on a copy of the LED
above. `ValueOrElse(f)` gives a `T&` as well, and `f` has to return one, of an object that
outlives the call; a `Result<T&>` does the same. A reference that is never absent, a member above
all, is a [`reference_wrapper`](#reference_wrapper).

## variant

```cpp
struct KeyPress { uint8_t key; };
struct Tick { uint32_t ms; };
using Event = utl::variant<KeyPress, Tick>;

utl::spsc_queue<Event, 8> events;  // from an interrupt to loop()

while (utl::optional<Event> const event{events.pop()}) {
  event->visit(utl::Overload(
      [](KeyPress const& press) { Enter(press.key); },
      [](Tick const& tick) { Blink(tick.ms); }));
}

Event const last{Tick{1000}};
if (KeyPress const* press{last.get_if<KeyPress>()}) { Enter(press->key); }
last.holds_alternative<Tick>();          // true; last.index() is 1
last.get<Tick>().ValueOr(Tick{0});       // a Result: VariantError::kWrongAlternative if not
```

`variant<Types...>` (`variant.h`) is `std::variant`: one value of one of its types, its
alternatives, always one of them. Made without a value it holds the first, value-initialized; a
value makes the alternative an overload for each type would take it as, leaving out those it
would narrow to, as in C++20, so `variant<uint8_t, uint16_t>{int32_t{300}}` does not compile,
and a `bool` alternative takes only a `bool`, an integer or an enum, never a class, a pointer, an
array, a function or a `float`, so that a text, a `float` or Arduino's `String` makes no `bool` on
avr-gcc 7.3 either, where C++20 would take a class that converts to `bool`. A number written as it is, `5`, is an
`int`, 16 bits on the Uno and 32 on the host, so `variant<int16_t, int32_t>{5}` holds the
`int16_t` on the one and the `int32_t` on the other: name the type, `int32_t{5}`. It is the
largest alternative and an index of 1 byte: an `Event` is 5 bytes on the Uno. If every
alternative is trivially copyable and can be assigned, the variant is trivially copyable, and a
`spsc_queue` takes it; any other alternative is copied, moved and destroyed when the variant is,
and assigned by destroying it and making the other, so that one with a `const` member is held as
well.

`index()`, `holds_alternative<T>()`, `get_if<T>()` and `visit(f)` are members, where the standard
has functions beside the class, which would have to be its friends; C++26 makes `visit()` a member
as well. `get_if<T>()` and `get_if<I>()` give a pointer, null for another alternative, and of a
temporary variant do not compile. `get<T>()` cannot throw `bad_variant_access`, so it returns a
copy in a `Result` with `VariantError::kWrongAlternative`, the group `variant`. `visit(f)` calls
`f` with the alternative and returns what it returns; a visitor that misses an alternative, or
returns another type for one, stops the build. Of a temporary variant, `MakeEvent().visit(f)`,
the alternative is passed moved out, and a visitor that returns a reference stops the build, as
the reference would point into what is gone at the end of the statement, where `std::visit`
lets it dangle. `Overload()` (`overload.h`) makes one visitor of a
lambda for each, as the `overloaded` of C++17's examples, which gnu++11 cannot write.
`emplace<T>(args...)` destroys the alternative held and makes a `T` of `args` in its place, for a
type that can be neither copied nor moved; an aggregate such as `KeyPress` is made of its fields
in parentheses only from C++20, so it is assigned as a value, `event = KeyPress{3}`. Each type
once, as an alternative is named by its type; never valueless, as nothing throws. `monostate`,
as in the standard, is an alternative that holds nothing: first among the types, it makes a
variant that may be empty, `variant<monostate, KeyPress, Tick>`, empty when made without a value,
and one whose first type has no default constructor. Left out are the constructors of
`in_place_type` and `in_place_index`, `swap()`, `<` and its like, and a visit of several
variants.

## reference_wrapper

```cpp
class Panel {
 public:
  explicit Panel(Display& display) : display_(display) {}
  void Clear() { display_.get().Clear(); }

 private:
  utl::reference_wrapper<Display> display_;  // not Display&, not Display*
};

utl::array<utl::reference_wrapper<Led>, 2> leds{{red, green}};
auto const read_only{utl::cref(red)};  // a utl::reference_wrapper<Led const>
```

`reference_wrapper<T>` (`reference_wrapper.h`) is `std::reference_wrapper`, with `get()`, the
conversion to `T&`, `ref()` and `cref()`. It is a pointer, 2 bytes, that is never null and owns
nothing: a member that is one leaves its class copyable and assignable, as a `T&` would not, and
says what a `T*` leaves open, that it is never null and no one deletes it. It binds an lvalue only,
never a temporary, and there is no `reference_wrapper()`; assigning one rebinds it, as in the
standard. It converts as a pointer does, to one of `T const` or of a base class. Left out is
`operator()`, which calls a function it refers to as `std::invoke`: the one costly part, and
nothing a member needs.

## function_ref

```cpp
void ForEachLed(utl::function_ref<void(Led&)> f) {  // no template, and no heap
  for (Led& led : leds) {
    f(led);
  }
}

uint8_t on{0};
ForEachLed([&on](Led& led) { on += led.IsOn(); });  // a lambda with its captures
ForEachLed(SwitchOff);                              // or a function
```

`function_ref<R(Args...)>` (`function_ref.h`) is C++26's `std::function_ref`: it refers to a
function, a lambda or an object with `operator()`, and calls it with `Args`, its result converted
to an `R`, or dropped for `void`. It is 4 bytes, a pointer to what it refers to and one to the code
that calls it, and owns nothing: no heap, no virtual function, and a function that takes one is no
template. It is meant for a parameter. It never copies a lambda, so the lambda has to outlive every
call: written as the argument, it lives until the call returns, but kept in a member it is gone
before the next call. One of a function, `= SwitchOff`, may be kept. There is no
`function_ref()`, so it is never empty; assigning a lambda is deleted, assigning another
`function_ref` or a function rebinds it. A null function pointer is [checked](#checked-access).
Left out are the signatures with `const` and `noexcept`, which gnu++11 cannot have.

```cpp
class Button {
 public:
  explicit Button(utl::function_ref<void()> on_press) : on_press_(on_press) {}

 private:
  utl::function_ref<void()> on_press_;  // kept: it refers to the LED, not to a lambda
};

Button button{{UTL_CW(&Led::Toggle), led}};  // Toggle() of led
ForEachLed(UTL_CW(&Led::Toggle));            // Toggle() of each LED, the argument of the call
```

A member function is bound to its object with `UTL_CW()`, where C++26 writes `std::cw<...>`:
`{UTL_CW(&Led::Toggle), led}` refers to `led` and calls its `Toggle()`, `{UTL_CW(&Led::Toggle),
&led}` keeps the pointer, and `UTL_CW(&Led::Toggle)` alone calls `Toggle()` of the first argument.
The function is a template argument, part of the code that calls it, so the `function_ref` is
still 4 bytes and refers to the object alone: unlike one of a lambda, it may be kept as long as the
object lives. It binds an lvalue, never a temporary, and calls a `const` member function of a
`const` object; a function that takes the object first binds as a member function does. A null
pointer to the object of a member function is [checked](#checked-access), a null function stops
the build.

`UTL_CW(value)` gives a `constant_wrapper<T, value>` (`constant_wrapper.h`), C++26's
`std::constant_wrapper`, a value carried in a type. C++26 deduces `T` from the value with
`template <auto>`, which gnu++11 lacks: so the type comes first, and the macro names it with
`decltype`. It holds `value`, `value_type` and `type`, and none of the standard's operators.

## inplace_function

```cpp
class Button {
 public:
  void OnPress(utl::inplace_function<void()> const& handler) { on_press_ = handler; }
  void Poll() {
    if (Pressed() && on_press_) {
      on_press_();
    }
  }

 private:
  utl::inplace_function<void()> on_press_;  // empty: nothing to call
};

button.OnPress([this] { Toggle(); });  // a copy of the lambda, kept inside
```

`inplace_function<R(Args...), Capacity>` (`inplace_function.h`) is `std::function` without the
heap, as SG14's `inplace_function` is: it keeps a copy of a function, a lambda with its captures or
an object with `operator()` in `Capacity` bytes of its own, by default two pointers, 4 bytes on
the Uno, room for `[this]` and a byte. A callable larger than that stops the build. It is
`Capacity` and 4 bytes, 8 by default: two pointers to code, one to call and one to copy and
destroy, which is null for a callable that is trivially copyable, as a lambda that captures
pointers, references or numbers, copied as its bytes. Where a `function_ref` refers to a lambda
that is gone after the call, it keeps one; it is copied and assigned as a value, and copies its
callable with it; a temporary one cannot be assigned to, as that would change nothing. It is empty when made without a callable, from `nullptr` or a null function
pointer, and after it was moved from; `operator bool` asks. A call of an empty one does nothing
and returns `R()`, [checked](#checked-access), where `std::function` throws; so `R` is `void` or
has a default constructor, and is never a reference. Left out are `swap()`, the comparisons with
`nullptr` and `target()`, which needs RTTI.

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
`kInvalidArgument`, no number where one should begin or a base not 2..36; `kOutOfRange`, a number
too large for its type; `kValueTooLarge`, a text that does not fit the buffer.
`utl::UseCharconvMessages()` turns their texts on. Beside the standard's pointer pairs,
`to_chars()` writes into a `span<char>` and gives the text as a `string_view`, and
`from_chars<T>()` reads from the front of a `string_view` and leaves it behind the number.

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
`Max()`](#min-and-max) are, for the same reason: the AVR core's macros `min()` and `max()` would
expand `numeric_limits<int>::max()` as well. Those of an integer are worked out of its width and
sign, so an `int` has the 16 bits of the Uno there and the 32 of a host here; those of `float` and
`double` are the compiler's, and on the Uno a `double` is a `float`. It has none of the standard's
other members, and of any other type it does not compile: not of `bool`, which a sketch takes for a
number by mistake rather than meant, nor of `long double`, whose width differs most between
targets, though the standard has limits of both; nor of an enum or a class, of which the
standard's gives zeros.

## Min and Max

```cpp
uint8_t const level{utl::Min(reading, kLevelMax)};
longest = utl::Max(longest, length);
```

`Min()` and `Max()` (`min_max.h`) are `std::min()` and `std::max()` of two values: the lesser and
the greater, the first where the two are equal, compared by `<` alone. Two differences. The
names: the Arduino core of the AVR defines `min()` and `max()` as macros, which would expand a
call of `utl::min()` as well, and evaluate an argument twice. And they return a copy, where the
standard's return a reference to an argument, which dangles once a temporary passed for it is
gone. Both arguments are of one type, as in the standard: two of different types are converted
by the caller, `utl::Min<uint16_t>(count, 300)`.

## all_of and any_of

```cpp
bool const any_pressed{utl::any_of(keys.begin(), keys.end(), IsPressed)};
bool const all_off{utl::all_of(levels.begin(), levels.end(),
                               [](uint8_t level) { return level == 0u; })};
```

`all_of()` and `any_of()` (`all_any_of.h`) are the standard's: whether a property, a function, a
lambda or an object to call, holds for every element of a range given by two iterators, or for
one of them. Each stops at the first element that decides it. One difference: they are
`constexpr` where the build is C++14 or later, which allows a `constexpr` loop, where the
standard's are so from C++20; in a sketch of gnu++11, as the Arduino IDE builds it, they are
plain functions, as Utl writes no recursion.

## to_underlying

```cpp
enum class Mode : uint8_t { kOff, kOn, kBlink };

uint8_t const index{utl::to_underlying(Mode::kBlink)};  // 2, to index a table by
```

`to_underlying()` (`utility.h`) is C++23's `std::to_underlying()`: the value of an enum as the type
that holds it, `uint8_t` for one of `uint8_t`, without a cast that names that type and has to
change when the enum's does. One difference: of a type that is no enum, the build stops with a
message that says so, where the standard's leaves the overload set.

## is_base_of

```cpp
template <typename Derived>
class Overlay {
 private:
  Overlay() {
    static_assert(utl::is_base_of<Overlay, Derived>::value, "Derived inherits Overlay");
  }
  friend Derived;
};
```

`is_base_of<Base, Derived>` (`type_traits.h`) is `std::is_base_of`: whether `Base` is a base of
`Derived`, public, private or ambiguous, or the same class, not a union. It has the member `value`
alone, a constant expression, and no `is_base_of_v`, which needs the variable templates of C++14.
The base above asserts in its constructor, as in its class body `Derived` is not complete yet, and
of an incomplete class the build stops.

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

`[]` is unchecked, unless [checked](#checked-access), and `test()` returns a `Result` with
`IndexError::kOutOfRange` beyond N, where the standard throws. `set()`, `reset()`, `count()`,
`all()`, `any()`, `none()`, `==` and `!=` are the standard's. A constant is made by the compiler
from an integer of up to 64 bits, `bitset<N>{0x05}`, or turned by `~`, as `~bitset<N>{1}` is
every bit but bit 0: in gnu++11, `set()` and `reset()` cannot be `constexpr`. Made at run time,
the integer of 64 bits is shifted by a call into the AVR's library. The operators of two bitsets
but `==` and `!=`, the shifts, `flip()` and the conversions to an integer and to text are not
there.

## Commands

```cpp
constexpr utl::array<utl::Option, 1> kBrightnessOptions PROGMEM{
    {{'B', utl::OptionType::kUint8}}};
utl::CommandReader<40> reader;

void loop() {
  if (reader.Read(Serial)) {  // "9 -B200" has come
    utl::CommandAnswer answer{Serial};
    utl::Command const command{utl::ReadCommand(reader.line(), 9)};
    if (command.number == 9) {
      answer.PrintCommand(9);
      utl::ReadOptions(command.options, utl::flash_span<utl::Option>{kBrightnessOptions},
                       [](utl::OptionArgument const& option) {
                         brightness = *option.value.get_if<uint8_t>();
                       },
                       answer);
      answer.PrintField('B', brightness);
    } else {
      answer.PrintError(utl::CommandError::kUnknownCommand);
    }
    answer.End();  // "9 B=200"
  }
}
```

A line protocol for a sketch that is set up over `Serial` while it runs (`command/`): a line is
the number of a command, 1 to the last a sketch has, and its options, each a `-`, its name, a printed char as a
letter, and its argument right behind it, `-B200`; it ends with LF or CR LF, as the Serial Monitor
sends either. `CommandReader` reads a line from a `Stream` as its bytes come, without waiting,
into a buffer of the size it is given; a longer one is cut, and says so.
`ReadCommand()` finds the number and the options in it, and `ReadOptions()` reads the options by a
table of the command's, in flash: a `uint8_t`, a `uint16_t`, as `from_chars()` reads them, or a
text up to the next `-`, a `string_view` into the line. It hands each option to a `function_ref`
and answers each it cannot read itself, and the reading goes on behind it.

Further types are each behind a switch of `config.h`, all 0 by default: a char,
`UTL_COMMAND_OPTION_CHAR`, the signed integers of 8 to 64 bits, `UTL_COMMAND_OPTION_INT8` to
`_INT64`, `uint32_t` and `uint64_t`, `UTL_COMMAND_OPTION_UINT32` and `_UINT64`, and a float,
`UTL_COMMAND_OPTION_FLOAT`. A switch and not a template, as the reader finds the type of an option
in its table only while it runs: each type switched on is linked, whether a table names it or not,
and a sketch turns on only those it reads. On the Uno, `examples/Commands` grows by 74 bytes of
flash for the char, some 250 to 550 for an integer of 8 to 32 bits or a `uint64_t`, 974 for an
`int64_t` and 2434 for a float, which links the soft-float routines of avr-libc.

`CommandAnswer` prints the answer, one line of parts apart by a space: the command's number, the
errors of its options as they come, then a field for each value, `B=200`: a text, or an integer
of any width, `T=-40`, and for a value that is of no option a name of its own in flash,
`RpcId=22`. An error is `Error=<code>`, with `:<name>` of the option it is of: `CommandError`
names the protocol's, 1 a line too long, 2 no such command, 3 no such option, 4 a number out of
range and 5 an option without its number, and 0 for none, which a command that carries something
out answers with; a sketch's own start at `kFirstOwnCommandError`, 6. An error of a part the
command calls has that part in front, `Api=3:Error=6`. A program on the PC reads a field by its
name and an error by its code, and so needs no text from the board.

An answer made of `Serial`, or of any other `Print`, calls its `write()`. One made of a function,
`utl::CommandAnswer answer{Put}`, writes each char through that function and calls no virtual
function of its own: on the AVR, where a vtable lies in RAM, a firmware whose port has none adds
none for the answer.

The protocol is that of the [Wordclock](https://github.com/theAndreas/Wordclock) firmware, made
reusable. On the Uno, `examples/Commands` with two commands takes 4370 bytes of flash and 249 of
RAM, `Serial` included.

## Checked access

What the standard leaves undefined, or what gives a placeholder here, can be reported before it
happens, for finding a mistake while a sketch is written, as the DET of AUTOSAR Classic does:
`value()` of a `Result` with an error, `*` and `->` of an empty `optional`, `[]` and
`flash_span::Read()` beyond the end, `[]`, `set()` and `reset()` of a `bitset` beyond N,
`front()` or `back()` of an empty `span`, `flash_span`, `string_view` or `inplace_vector`,
`pop_back()` of an empty `inplace_vector`, `erase()` beyond its end and one made of more elements
than it holds, which then each do nothing or keep what fits, and `remove_prefix()` or
`remove_suffix()` of more than there is, which then leaves an empty view, a `function_ref` made of a
null function pointer, or of a member function and a null pointer to its object, and a call of an
empty `inplace_function`, which returns `R()`. With `UTL_CHECK_ACCESS` at 1, set for the whole build
as `config.h` says, each goes to `utl::ReportMisuse()` first, which prints `utl: [] beyond the end`
on `Serial`:

```cpp
// A report of your own, in a .cpp of the sketch, replaces the default.
namespace utl {
void ReportMisuse(Misuse) {
  digitalWrite(LED_BUILTIN, HIGH);  // stays lit: something was misused
}
}  // namespace utl
```

At 0, the default, nothing of it is compiled: every example is the same to the byte as without
it. The default report lies in a file of its own and the library is linked as an archive
(`dot_a_linkage`), as in MaxMatrix: a sketch with a report of its own pulls in no `Serial`, 13
bytes of RAM against 190 with the default. A report of your own belongs in a `.cpp` of the
sketch, not the `.ino`, for which arduino-cli writes prototypes outside the namespace.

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

## vtables in flash

utl has no virtual function and no vtable of its own. The Arduino core has: `HardwareSerial`,
whose vtable avr-gcc keeps in RAM, as it reads data with `LD` from the data space and the linker
copies all of `.rodata` into RAM at start-up.

The GCC plugin [avr-flash-vtbl](https://github.com/jcmvbkbc/avr-flash-vtbl) puts the vtables into
flash instead: it marks the vtable types `__flash`, and a virtual call then reads its function
pointer with `LPM`. A copy of it, at upstream commit `fbc6ed9`, lies in `tools/avr-flash-vtbl/`
under its own licence, the GPL v2; it is a tool of the build and links nothing into a sketch.
utl needed it while its groups were virtual; it now saves only the core's 18 bytes, and the
examples are built with it to show that utl does not depend on it.

<!-- sizes -->
| Example | Flash, ram | Flash, flash | Flash, checked | RAM, ram | RAM, flash | RAM, checked |
|---|---|---|---|---|---|---|
| Basics | 2474 | 2474 | 2474 | 196 | 178 | 196 |
| Commands | 4370 | 4370 | 4782 | 249 | 231 | 253 |
| Keypad | 2452 | 2452 | 2764 | 212 | 194 | 212 |
| SelfCheck | 25696 | 25696 | 28626 | 442 | 412 | 452 |
<!-- /sizes -->

`ram` keeps the vtables in RAM, the default of avr-gcc; `flash` puts them into flash with the
plugin; `checked` is `ram` with `UTL_CHECK_ACCESS` at 1. `SelfCheck` checks more in `checked`,
which is most of what it adds there. All for `arduino:avr:uno`, Arduino AVR Boards 1.8.8, built by
arduino-cli with the core's avr-gcc 7.3.0, as a sketch is built. The examples are built a second
time, by CMake with avr-gcc 14 from apt, for the stack below; no sketch gets those sizes, so the
table leaves them out.

**Every C++ file of a sketch has to be compiled with the plugin**, the Arduino core included. A
file compiled without it reads a vtable in flash from RAM and jumps anywhere; the linker does not
notice. `tools/compile_examples.sh` therefore fails when a vtable of the flash build lies in RAM.

The Arduino IDE passes no flags per sketch. To use the plugin there, add to the
`platform.local.txt` beside the `platform.txt` of the AVR core:

```text
compiler.cpp.extra_flags=-fplugin=/full/path/to/avr-flash-vtbl.so
```

A plugin loads only into the `cc1plus` it was built for: build it again after an update of the AVR
core. `make setup` builds one for each avr-gcc, `build/avr-flash-vtbl.so` for the core's and
`build/avr-flash-vtbl-cmake.so` for the one from apt.

## The deepest stack

`make stack` adds up the deepest stack of each example of the target `cmake`, from the call
graphs avr-gcc 14 writes, as avr-gcc 7.3 of the core cannot, and fails where it does not fit the
RAM that `.data` and `.bss` leave: the template's `tools/lib/stack/avr_stack.py`, its interrupts
included. A call through a pointer, as a virtual function of the core's `Print`, a
`function_ref` or an `inplace_function` makes, is taken to reach every function whose address
the program takes. Where that would be a recursion that cannot happen, a rule of
`tools/stack.toml` says what such a call never reaches, each with its reason; they are facts of
these examples, not of every sketch. `tools/stack_cuts.txt` lists the calls each rule cuts, and
`make stack` fails where they change, so that a changed example has the reasons read again.
`SelfCheck` takes 228 bytes at most in `checked`, of 1622
free; what it measures at run time, the paths its checks take, stays below.

## Build and check

Needs `arduino-cli`, a host `g++` and `clang`, `simavr`, `uv` and `jq`; for the tests on the
host CMake, Ninja and GoogleTest (`libgtest-dev`), and for the target `cmake` avr-gcc and
avr-libc from apt (`gcc-avr`, `avr-libc`); for the reference Doxygen. The dev container
below has them all. `make` lists every build and check:

```bash
make setup          # arduino:avr 1.8.8, and a plugin for each avr-gcc in build/
make lint           # clang-format, cpplint, shellcheck, actionlint, ruff; make fmt formats
make tests          # the tests on the host, by GCC, in both variants
make clang          # the same by clang
make sanitize       # the same under AddressSanitizer and UBSan
make coverage       # the same with --coverage: what of src/ they reach
make tidy           # clang-tidy: library and examples as for the Uno, and the tests
make headers        # every header compiled on its own, for the host and for the Uno
make self-check     # examples/SelfCheck in simavr, for each target in each variant
make examples       # every example for each target in each variant, fails on a warning
make stack          # the deepest stack of each example of the target cmake
make docs           # the reference from the Doxygen blocks, in build/docs/html
make keypad         # examples/Keypad in simavr with keys pressed, ~40 s a variant
make check          # all of it but keypad, warnings as errors, as CI
```

The checks, CI and the dev container come from the template
[embedded-cpp-template](https://github.com/theAndreas/embedded-cpp-template), and `uv run
copier update` brings its newest version. What is Utl's own for them lies in `tools/project.sh`:
the two targets, the board, the pinned core, the three variants and their flags, the plugins,
and the check that the flash variant leaves no vtable in RAM; in `tools/stack.toml`, the rules of
`make stack`, and in `tools/stack_cuts.txt` what they cut; and in `tools/project.mk`, the target `keypad`.

The dev container in `.devcontainer/` carries all of it, with clangd for IntelliSense, which
`.clangd` points at the compilation databases of CMake and of `tools/tidy.sh`; see
[its README](.devcontainer/README.md).

The tests on the host (`test/`) run the library against a mock of the Arduino core
(`test/mock/`), built as gnu++11 as avr-gcc builds it, as built by default and with misuse
checked, as `SelfCheck` is. They reach every line and every branch of `src/`; gcov counts a
template per instance, so the report merges them per line. What they cannot see is the AVR itself:
the host has no separate flash, so a text in flash read as one in RAM passes there. That, and the
core's vtables in flash, is what `SelfCheck` in simavr is for.

What must not compile has tests too. Each file in `test/compile_fail/` uses utl wrongly, an
`Inspect()` whose function returns a value, say, and names in a line `// Expected: ...` the
message of the `static_assert` that has to stop it. CMake makes a test of each, which calls the
compiler on the file and passes only if that message comes; a `static_assert` that went missing
fails it. A new case is a new file there, nothing else.

CI runs the same targets on every pull request: the builds and tests in
`.github/workflows/ci.yml`, the analysers in `.github/workflows/static-analysis.yml`; the table
of flash and RAM lands in the summary of the job "Examples". `make keypad` runs apart, in
`.github/workflows/keypad.yml`, for a pull request that changes the sketch or what of the library
it uses, and by hand ("Run workflow"), as simavr takes about 40 s a variant for its 0.3 s of keys.

The reference, built from the Doxygen blocks of `src/`, is published at
<https://theandreas.github.io/Utl/>; how a block is written, and how it is checked, is in
[docs/documentation.md](docs/documentation.md). `tools/docs.sh` builds it and fails on a block
Doxygen cannot read or an entity of the API without one; CI runs it on every pull request
(`.github/workflows/docs.yml`) and publishes it from `main`.

The code follows the [Google C++ Style Guide](https://google.github.io/styleguide/cppguide.html),
the scripts the [Shell Style Guide](https://google.github.io/styleguide/shellguide.html).
Three exceptions are forced by Arduino: sources end in `.cpp`, as `arduino-cli` compiles no
`.cc`, and so do the tests on the host, which it never sees, so that one ending holds throughout;
the header `Utl.h` is named after the library, as Arduino expects; and a sketch
includes its own headers without a directory (see `examples/CPPLINT.cfg`). One is chosen:
`const` stands right of what it qualifies, `char const*` and `Status const&`, as in MaxMatrix.
The guide prefers it on the left but does not require it; `.clang-format` moves it, and
`tools/lint.sh` fails on one on the left.

`tools/lint.sh` and `tools/tidy.sh` fetch their tools from PyPI through `uvx`, at fixed versions, so
that nothing has to be installed. `.clang-tidy` turns on broad groups of checks and turns off, each
with its reason, what contradicts the Google style or cannot be had on the AVR. It also checks Google's names
with `readability-identifier-naming`, a private member ending in `_`, a parameter in `snake_case`,
a constant with `k`, apart from what mimics the standard library and the accessors, which Google
names like variables: clang-format cannot rename, and cpplint does not look at names.

Nothing has run on a board yet; `SelfCheck` should print the same there as in simavr.

## License

GPL-3.0-or-later, see `LICENSE`. The plugin in `tools/avr-flash-vtbl/` is under its own licence,
the GPL v2, in its `COPYING`.
