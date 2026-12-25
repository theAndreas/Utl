# Errors

An error is a code within a group, `font: unknown char` or `bus: nack`, and a group is identified
by its address: no one hands out group ids, and a library or a sketch adds a group of its own
without changing this one. It tries out the variant "by its address" of
[MaxMatrix' error-handling.md](https://github.com/theAndreas/MaxMatrix/blob/main/docs/error-handling.md#domains-what-makes-one-unique).
[A first look](../README.md#a-first-look) shows them in use.

## Defining a group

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

## The types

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
must be looked at itself, `UTL_NODISCARD utl::Status Begin();`. `utl::Discard(Get())` drops a
value on purpose ([Helpers](helpers.md#utl_nodiscard-and-discard)). The Arduino IDE shows the warning once "Compiler warnings" is set above "None".

## Texts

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
group had a vtable in RAM, which only the plugin of [vtables in flash](vtables-in-flash.md) moved.
Now a group is the address of its name, which lies in flash anyway, and the texts of the groups
that are on are a list through their `Messages` objects, 7 bytes of RAM each, in the sketch that
turns them on.

On the Uno, with `Basics` printing both of its groups in words: 2452 bytes of flash and 204 of RAM,
against 2376 and 208 with virtual groups, or 2378 and 174 with those and the plugin. The 76 bytes
are the search through the list and the printing of a code, which a sketch that prints an error
links whether it needs it or not. A sketch that makes errors and prints none links neither, nor
any text.
