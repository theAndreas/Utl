# Values and callables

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
[checked](checked-access.md) like those of an `optional<T>`. `value()` gives a `Result<T&>`. One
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
`function_ref` or a function rebinds it. A null function pointer is [checked](checked-access.md).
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
pointer to the object of a member function is [checked](checked-access.md), a null function stops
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
and returns `R()`, [checked](checked-access.md), where `std::function` throws; so `R` is `void` or
has a default constructor, and is never a reference. Left out are `swap()`, the comparisons with
`nullptr` and `target()`, which needs RTTI.
