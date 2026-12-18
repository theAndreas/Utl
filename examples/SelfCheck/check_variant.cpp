// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * `variant`, as a message that is one of several, made, read and visited as
 * avr-gcc builds it; and of an alternative that is not trivially copyable,
 * copied and destroyed through code of its own.
 */

#include <Utl.h>
#include <WString.h>
#include <stdint.h>

#include "self_check.h"

namespace self_check {
namespace {

struct KeyPress {
  uint8_t key;
};

struct Tick {
  uint32_t ms;
};

using Event = utl::variant<KeyPress, Tick>;

/*
 * kValue is whether a Variant is made of an Arg, as a sketch would make it.
 * The Arg is a null pointer dereferenced in decltype, which evaluates nothing:
 * a value of the type without a function to declare for it.
 */
template <typename Variant, typename Arg, typename = void>
struct Makes {
  static constexpr bool kValue{false};
};
template <typename Variant, typename Arg>
struct Makes<Variant, Arg,
             decltype(static_cast<void>(
                 Variant{*static_cast<Arg*>(nullptr)}))> {
  static constexpr bool kValue{true};
};

/*
 * avr-gcc 7.3 counts neither a pointer to bool as narrowing, as C++20 does
 * since P1957, nor a float, as C++11 does already and avr-gcc 7.3 misses, and
 * lets a class through that converts by a pointer, as String does: the
 * variant has to leave the bool out of each itself. Checked when compiling, by
 * the compiler of the board. A float is named here as a type to check, not
 * computed with (H-7).
 */
using Flagged = utl::variant<bool, KeyPress>;
static_assert(!Makes<Flagged, String>::kValue,
              "a String makes no bool of a variant");
static_assert(!Makes<Flagged, float>::kValue,
              "a float makes no bool of a variant");
static_assert(!Makes<Flagged, void (*)()>::kValue,
              "a pointer to a function makes no bool of a variant");
static_assert(Makes<Flagged, bool>::kValue, "a bool makes the bool");

static_assert(sizeof(Event) == 5,
              "a variant is its largest alternative and an index of 1 byte");
static_assert(__is_trivially_copyable(Event),
              "a variant of trivially copyable alternatives is trivially "
              "copyable, as a spsc_queue asks");

// A press of key 7, or a tick of 1000 ms, both from the codes, which are
// volatile: the target picks the alternative, not the compiler.
Event MakeEvent(bool press) {
  if (press) {
    return KeyPress{codes[2]};
  }
  return Tick{static_cast<uint32_t>(codes[1]) * 1000u};
}

/*
 * Not inlined, here and below: inlined into setup(), as a function called
 * once is, their variants would stay in its frame, under every check that
 * follows, as avr-gcc 7.3 shares no slots between functions it inlines; the
 * stack of SelfCheck took 264 bytes so, against 243 without.
 */
[[gnu::noinline]] void CheckMessages() {
  Event const press{MakeEvent(codes[1] == 1)};
  Event const tick{MakeEvent(codes[0] == 1)};

  Check((press.index() == 0) && press.holds_alternative<KeyPress>() &&
            (tick.index() == 1) && tick.holds_alternative<Tick>(),
        F("variant holds the alternative it is made of"));
  // Each checked for null before it is read: a wrong alternative prints FAIL
  // rather than reading address 0.
  KeyPress const* const held_press{press.get_if<KeyPress>()};
  Tick const* const held_tick{tick.get_if<1>()};
  bool const press_read{(held_press != nullptr) && (held_press->key == 7)};
  bool const tick_read{(held_tick != nullptr) && (held_tick->ms == 1000)};
  Check(press_read && tick_read && (press.get_if<Tick>() == nullptr),
        F("variant::get_if gives the alternative or null"));

  utl::Status const wrong{press.get<Tick>().status()};
  PrintStatus(wrong);
  Check((tick.get<Tick>().ValueOr(Tick{0}).ms == 1000) &&
            (wrong == utl::VariantError::kWrongAlternative),
        F("variant::get returns a Result"));

  auto const value{utl::Overload(
      [](KeyPress const& key_press) -> uint32_t { return key_press.key; },
      [](Tick const& elapsed) { return elapsed.ms; })};
  Check((press.visit(value) == 7) && (tick.visit(value) == 1000),
        F("variant::visit calls the lambda of the alternative"));
}

// avr-gcc 7.3 does not count a pointer to bool as narrowing, as C++20 and the
// compilers of the host do; the variant has to leave the bool out.
[[gnu::noinline]] void CheckNoBoolOfAPointer() {
  utl::variant<bool, utl::string_view> const text{"text"};
  Check(text.holds_alternative<utl::string_view>(),
        F("variant makes no bool of a pointer"));
}

[[gnu::noinline]] void CheckNotTriviallyCopyable() {
  using Action = utl::variant<uint8_t, utl::inplace_function<void()>>;
  uint8_t calls{codes[0]};

  Action copy{utl::inplace_function<void()>{[&calls] { ++calls; }}};
  Action assigned{uint8_t{1}};
  assigned = copy;    // The byte for a copy of the function
  copy = uint8_t{2};  // The function destroyed, the byte made
  utl::inplace_function<void()> const* const action{assigned.get_if<1>()};
  if (action != nullptr) {
    (*action)();
  }

  uint8_t const* const number{copy.get_if<uint8_t>()};
  bool const number_made{(number != nullptr) && (*number == 2)};
  Check((calls == 1) && number_made,
        F("variant of an inplace_function copies and destroys it"));
}

}  // namespace

void CheckVariant() {
  CheckMessages();
  CheckNoBoolOfAPointer();
  CheckNotTriviallyCopyable();
}

}  // namespace self_check
