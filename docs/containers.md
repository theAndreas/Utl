# Containers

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
  `operator[]` stays unchecked, unless [checked](checked-access.md). The group `IndexError` costs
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

## inplace_vector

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
`erase()` beyond the end do nothing, [checked](checked-access.md), where the standard leaves them
undefined. Of a temporary one, as of a temporary array, `[]`, `front()` and `back()` give the
element moved out, and what would point into it does not compile.

One made empty is a constant: a global one lies in `.bss` and costs no code to set up. One made of
a braced list, `{2, 3, 4}`, is set up when the sketch starts, with the list in RAM besides; a table
that never changes is cheaper as a `constexpr` array. A braced list needs `std::initializer_list`,
which avr-gcc lacks: Utl defines it where no `<initializer_list>` is found, laid out as GCC's own and
under its include guard, so that a library that brings the header keeps its own. A list of more
than `N` keeps the first `N`, [checked](checked-access.md); a constant that does not fit `T` narrows,
as in the standard, which Arduino's flags let pass with a warning.

Left out are the `try_` and `unchecked_` variants, which `push_back()` covers; a constructor of `n`
elements, which `resize()` does; and `reserve()`, `shrink_to_fit()`, `swap()`, `assign()`,
`append_range()` and `<`.

## flash_span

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
as there; `[]`, `front()`, `back()` and `Read()` are [checked](checked-access.md). `Read()`, and
`at()` with an object as well, copy an element into an object the caller already has, rather than
return it: for an element larger than a few bytes, a glyph of a font, the copy of a returned one
costs flash.

It is made of a C array or a `utl::array` only explicitly, `flash_span<uint8_t>{kSmiley}`, as the
type of an array does not tell where it lies: one of an array in RAM reads whatever lies in flash
at that address, and nothing stops it. Flash beyond 64 KB, which `pgm_read_byte_far()` reads on a
Mega, is left out, as Utl is for the Uno.

## spsc_queue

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
