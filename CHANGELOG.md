# Changes

What changed in each version of Utl, and what a user of the library has to do to take it.
What the next version brings is in `changelog.d/`, an entry for each change, until its release
gathers them here: `make changelog`, with `VERSION=` for the first one.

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
