# Helpers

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

## Clamp

```cpp
int8_t const speed{utl::Clamp(wanted, kSlowest, kFastest)};
```

`Clamp()` (`clamp.h`) is `std::clamp()` of C++17: a value kept within two bounds, the bound where
it lies beyond one, compared by `<` alone. It is named as `Min()` and `Max()` are and returns a
copy as they do, and takes one type for all three: `utl::Clamp<int16_t>(offset, 0, 300)`. The
lower bound comes first; the wrong way round, the result of integers is the second.

## DivideUp

```cpp
constexpr uint16_t kBytes{utl::DivideUp<uint16_t>(kLeds, 8u)};  // 9 for 65 LEDs
```

`DivideUp()` (`divide_up.h`) divides one unsigned integer by another and rounds up, for how many
it takes to hold something. The usual `(a + b - 1) / b` overflows near the end of the type, this
does not, and it divides in the width of the type it is given.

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

## is_same, is_default_constructible and conjunction

```cpp
template <typename... States>
class Machine {
  static_assert(utl::conjunction<utl::is_default_constructible<States>...>::value,
                "each state has a default constructor");
};
```

Three more of the standard's traits (`type_traits.h`), each with the member `value` alone, for a
template that says in words what it asks of its types:

- `is_same<A, B>`: whether the two are one type; `const` counts.
- `is_default_constructible<T>`: whether `T()` makes a `T`. One difference: it is false of an
  array, where the standard's asks the element.
- `conjunction<Traits...>`: whether each trait holds, true of none, as in C++17. It stops at the
  first that fails and does not instantiate those after it.

## UTL_NODISCARD and Discard

```cpp
UTL_NODISCARD utl::Status Begin();

utl::Discard(Send(frame));  // sent again on the next tick
```

`UTL_NODISCARD` (`attributes.h`) marks a function whose result must not be ignored:
`[[nodiscard]]`, which avr-gcc 7.3 takes in C++11 already, and GCC's `warn_unused_result` where a
compiler does not. `Discard()` drops such a result on purpose, with no warning on any compiler,
where a cast to `void` still warns through `warn_unused_result`.
