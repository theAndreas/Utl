// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// variant: one value of several types.

#include <gtest/gtest.h>
#include <utl/inplace_function.h>
#include <utl/optional.h>
#include <utl/overload.h>
#include <utl/spsc_queue.h>
#include <utl/string_view.h>
#include <utl/variant.h>
#include <utl/variant_error.h>

#include <cstdint>
#include <type_traits>

#include "test/support/fixtures/unit/utl/variant_fixture.h"

namespace utl_test {
namespace {

using utl::monostate;
using utl::Overload;
using utl::variant;
using utl::VariantError;

// Tests the size of two variants as the compiler sees it, for the RAM each
// takes on the AVR.
TEST_F(VariantTest, TakesOneByteBesideItsLargestAlternative) {
  // An index of 1 byte beside the largest alternative.
  static_assert(sizeof(variant<uint8_t, uint16_t>) == 4);
  static_assert(sizeof(Event) == 8);
}

// Tests a variant of trivially copyable alternatives and one of an
// alternative that is not, as the compiler sees them.
TEST_F(VariantTest, IsTriviallyCopyableWhereEveryAlternativeIs) {
  // Trivially copyable when every alternative is, so that a spsc_queue takes
  // it.
  static_assert(std::is_trivially_copyable_v<Event>);
  static_assert(std::is_trivially_destructible_v<Event>);
  static_assert(!std::is_trivially_copyable_v<Mixed>);
  static_assert(!std::is_trivially_destructible_v<Mixed>);
}

// Tests an alternative neither copied nor moved, one only moved and one only
// copied, each of which leaves its mark on the traits of the variant.
TEST_F(VariantTest, CopiesAndMovesOnlyWhereEveryAlternativeCan) {
  // Copied only where each alternative is, and moved where each is, or else
  // copied, so that a trait, as a container asks it, tells the truth; assigned
  // likewise, as assigning destroys one and makes the other.
  static_assert(!std::is_copy_constructible_v<variant<uint8_t, Pinned>>);
  static_assert(!std::is_move_constructible_v<variant<uint8_t, Pinned>>);
  static_assert(!std::is_copy_assignable_v<variant<uint8_t, Pinned>>);
  static_assert(!std::is_move_assignable_v<variant<uint8_t, Pinned>>);
  static_assert(!std::is_copy_constructible_v<variant<uint8_t, MovedOnly>>);
  static_assert(std::is_move_constructible_v<variant<uint8_t, MovedOnly>>);
  static_assert(!std::is_copy_assignable_v<variant<uint8_t, MovedOnly>>);
  static_assert(std::is_move_assignable_v<variant<uint8_t, MovedOnly>>);
  static_assert(std::is_copy_constructible_v<variant<uint8_t, CopiedOnly>>);
  static_assert(std::is_move_constructible_v<variant<uint8_t, CopiedOnly>>);
  static_assert(std::is_copy_assignable_v<variant<uint8_t, CopiedOnly>>);
  static_assert(std::is_move_assignable_v<variant<uint8_t, CopiedOnly>>);
  // Deciding it costs no byte.
  static_assert(sizeof(variant<uint8_t, MovedOnly>) == 2);
}

// Tests a constant variant made, asked, compared and visited when compiled,
// as each of these functions is constexpr.
TEST_F(VariantTest, IsMadeAskedAndReadWhenCompiled) {
  constexpr Event kTick{Tick{5}};

  static_assert(kTick.index() == 1);
  static_assert(kTick.holds_alternative<Tick>());
  static_assert(!kTick.holds_alternative<KeyPress>());
  static_assert(kTick.get_if<1>()->ms == 5);
  static_assert(kTick.get_if<Tick>()->ms == 5);
  static_assert(kTick.get_if<KeyPress>() == nullptr);
  static_assert(Event{}.index() == 0);
  static_assert(kTick == Event{Tick{5}});
  static_assert(kTick != Event{Tick{6}});
  static_assert(kTick != Event{KeyPress{5}});
  static_assert(
      kTick.visit(Overload([](KeyPress const&) { return 0u; },
                           [](Tick const& tick) { return tick.ms; })) == 5);
}

// Tests a variant made without a value, which holds a 0 of its first
// alternative and not what its bytes held before.
TEST_F(VariantTest, HoldsTheFirstAlternativeValueInitializedByDefault) {
  // Of an alternative that is not trivially copyable, so that the compiler
  // makes it when running, as a test of coverage counts it, and not before.
  Mixed const value;

  EXPECT_EQ(value.index(), 0u);
  ASSERT_NE(value.get_if<uint8_t>(), nullptr);
  EXPECT_EQ(*value.get_if<uint8_t>(), 0);
}

// Tests a variant of either message, which index() and holds_alternative()
// tell apart.
TEST_F(VariantTest, HoldsTheAlternativeItIsMadeOf) {
  Event const press{KeyPress{3}};
  Event const tick{Tick{1000}};

  EXPECT_EQ(press.index(), 0u);
  EXPECT_TRUE(press.holds_alternative<KeyPress>());
  EXPECT_FALSE(press.holds_alternative<Tick>());
  EXPECT_EQ(tick.index(), 1u);
  EXPECT_TRUE(tick.holds_alternative<Tick>());
  EXPECT_FALSE(tick.holds_alternative<KeyPress>());
}

// Tests a uint16_t, which the uint8_t would narrow and so goes to the
// uint32_t, and a bool, which goes to the bool and not to the int32_t.
TEST_F(VariantTest, ChoosesTheAlternativeAsAnOverloadWould) {
  variant<uint8_t, uint32_t> const widened{uint16_t{300}};
  variant<int32_t, bool> const exact{true};

  EXPECT_TRUE(widened.holds_alternative<uint32_t>());
  EXPECT_EQ(*widened.get_if<uint32_t>(), 300u);
  EXPECT_TRUE(exact.holds_alternative<bool>());
}

// Tests, when compiled, the values that make a variant and those that do not,
// as the overload an alternative would be and the narrowing decide.
TEST_F(VariantTest, IsMadeOnlyOfAValueThatConvertsWithoutNarrowing) {
  // Made of a value only where one alternative takes it as an overload would,
  // and none narrows it: an int16_t makes the int32_t of a variant of a
  // uint8_t and an int32_t, as it would narrow to the uint8_t; an int32_t
  // makes neither of a uint8_t and a uint16_t; and a uint8_t neither message,
  // as neither converts from it, though either can be made of it in braces.
  static_assert(std::is_constructible_v<variant<uint8_t, int32_t>, int16_t>);
  static_assert(!std::is_constructible_v<variant<uint8_t, uint16_t>, int32_t>);
  static_assert(!std::is_constructible_v<Event, uint8_t>);
  static_assert(!std::is_convertible_v<Event, KeyPress>);
}

void DoNothing() {}

// A pointer makes no bool, as in C++20: a text makes the string_view and a
// function the inplace_function, though either is a pointer that converts to
// a bool. SelfCheck shows it on avr-gcc 7.3, which alone would take the bool.
TEST_F(VariantTest, MakesNoBoolOfAPointer) {
  struct Member {
    int value;
  };
  // Nor of a pointer that only a bool would take, to an object or to a
  // member.
  static_assert(!std::is_constructible_v<variant<bool, uint8_t>, char const*>);
  static_assert(
      !std::is_constructible_v<variant<bool, uint8_t>, int Member::*>);

  variant<bool, utl::string_view> const text{"text"};
  variant<bool, utl::inplace_function<void()>> const action{&DoNothing};
  variant<bool, uint8_t> const flag{true};

  EXPECT_TRUE(text.holds_alternative<utl::string_view>());
  EXPECT_TRUE(action.holds_alternative<utl::inplace_function<void()>>());
  EXPECT_TRUE(flag.holds_alternative<bool>());
}

// A class goes to the alternative it converts to, never to the bool.
TEST_F(VariantTest, GivesAClassTheAlternativeItConvertsTo) {
  // Implicit, as the conversion is what is tested (C-4).
  struct Flag {
    // NOLINTNEXTLINE(google-explicit-constructor)
    operator bool() const { return true; }  // NOLINT(runtime/explicit)
  };
  struct ToText {
    // NOLINTNEXTLINE(google-explicit-constructor)
    operator char const*() const { return "text"; }  // NOLINT(runtime/explicit)
  };
  // Nor of a class, which C++20 lets make a bool by its operator bool, or by
  // a pointer it converts to.
  static_assert(!std::is_constructible_v<variant<bool, KeyPress>, Flag>);
  static_assert(!std::is_constructible_v<variant<bool, KeyPress>, ToText>);
  // The class goes to a number it converts to, as there it does not narrow.
  static_assert(std::is_constructible_v<variant<bool, uint8_t>, Flag>);

  variant<bool, uint8_t> const number{Flag{}};
  variant<bool, char const*> const text{ToText{}};

  EXPECT_TRUE(number.holds_alternative<uint8_t>());
  EXPECT_EQ(*number.get_if<uint8_t>(), 1);
  EXPECT_TRUE(text.holds_alternative<char const*>());
}

// Tests, when compiled, the values a bool alternative takes and those it
// refuses as they would narrow to it.
TEST_F(VariantTest, MakesABoolOnlyOfWhatDoesNotNarrowToIt) {
  enum class Level : uint8_t { kLow, kHigh };

  // Not of floating point, which narrows to bool since C++11, but not to
  // avr-gcc 7.3, a bug of GCC fixed in GCC 10.
  static_assert(!std::is_constructible_v<variant<bool, KeyPress>, float>);
  // A bool, an integer or an enum it still takes, where it does not narrow.
  static_assert(std::is_constructible_v<variant<bool, Level>, bool>);
  static_assert(!std::is_constructible_v<variant<bool, Level>, int>);
}

// A vector of GCC and clang: an odd type, of no class and no number, which
// the rule of a bool alternative must not stop the build at, beside a bool or
// not.
using Lanes = uint8_t __attribute__((vector_size(4)));

// Tests such a vector alone among the alternatives and beside a bool, where
// the rule of the bool looks at it.
TEST_F(VariantTest, TakesAnOddTypeBesideABoolOrNot) {
  Lanes const lanes{1, 2, 3, 4};

  variant<Lanes, char const*> const alone{lanes};
  variant<bool, Lanes> const beside{lanes};

  EXPECT_EQ(alone.index(), 0u);
  EXPECT_EQ(beside.index(), 1u);
}

// Tests a pointer by type and one by index, which are the same, and a
// write through the one that the other then reads.
TEST_F(VariantTest, GivesTheAlternativeByTypeOrIndex) {
  Event press{KeyPress{3}};

  ASSERT_NE(press.get_if<KeyPress>(), nullptr);
  EXPECT_EQ(press.get_if<KeyPress>()->key, 3);
  EXPECT_EQ(press.get_if<0>(), press.get_if<KeyPress>());
  press.get_if<0>()->key = 4;
  EXPECT_EQ(press.get_if<KeyPress>()->key, 4);
}

// Tests the alternative not held, by type and by index, of either message
// and through a const reference, so that a caller can ask before reading.
TEST_F(VariantTest, GivesNullForAnotherAlternative) {
  Event press{KeyPress{3}};
  Event tick{Tick{1000}};
  Event const& constant{press};

  EXPECT_EQ(press.get_if<Tick>(), nullptr);
  EXPECT_EQ(press.get_if<1>(), nullptr);
  EXPECT_EQ(tick.get_if<KeyPress>(), nullptr);
  EXPECT_EQ(tick.get_if<0>(), nullptr);
  EXPECT_EQ(constant.get_if<Tick>(), nullptr);
  EXPECT_EQ(constant.get_if<1>(), nullptr);
}

// Tests the alternative held, by type and by index, of a named variant and
// of a temporary, whose copy outlives it.
TEST_F(VariantTest, GetReturnsACopyOfTheAlternative) {
  Event const tick{Tick{1000}};

  EXPECT_EQ(tick.get<Tick>().ValueOr(Tick{0}).ms, 1000u);
  EXPECT_EQ(tick.get<1>().ValueOr(Tick{0}).ms, 1000u);
  EXPECT_EQ(Event{KeyPress{7}}.get<KeyPress>().ValueOr(KeyPress{0}).key, 7);
}

// Tests the alternative not held, by type and by index, for which there is
// no value to give but the error.
TEST_F(VariantTest, GetReturnsWrongAlternativeForAnother) {
  Event const tick{Tick{1000}};

  EXPECT_EQ(tick.get<KeyPress>().status(), VariantError::kWrongAlternative);
  EXPECT_EQ(tick.get<0>().status(), VariantError::kWrongAlternative);
}

// Tests one visitor on either message, of which each reaches its own lambda
// and returns what that lambda returns.
TEST_F(VariantTest, VisitCallsTheVisitorWithTheAlternative) {
  auto const describe{Overload([](KeyPress const& press) { return press.key; },
                               [](Tick const&) { return uint8_t{0xff}; })};
  Event const press{KeyPress{3}};
  Event const tick{Tick{1000}};

  EXPECT_EQ(press.visit(describe), 3);
  EXPECT_EQ(tick.visit(describe), 0xff);
}

// Tests a visitor that takes the alternative by reference and changes it in
// the variant, not in a copy.
TEST_F(VariantTest, VisitGivesAVisitorTheAlternativeToChange) {
  Event tick{Tick{1000}};

  tick.visit(Overload([](KeyPress& press) { press.key = 0; },
                      [](Tick& value) { value.ms += 5; }));

  EXPECT_EQ(tick.get_if<Tick>()->ms, 1005u);
}

// Tests a visitor that returns a reference into the alternative, through
// which a write reaches the variant, and not the lambda of the other.
TEST_F(VariantTest, VisitPassesOnAReferenceTheVisitorReturns) {
  Event tick{Tick{1000}};
  uint32_t spare{0};

  uint32_t& ms{
      tick.visit(Overload([&spare](KeyPress&) -> uint32_t& { return spare; },
                          [](Tick& value) -> uint32_t& { return value.ms; }))};
  ms = 7;

  EXPECT_EQ(tick.get_if<Tick>()->ms, 7u);
  EXPECT_EQ(spare, 0u);
}

// Tests a temporary of either message, whose alternative a visitor may
// move from, and a named variant, whose it may not.
TEST_F(VariantTest, VisitGivesTheAlternativeOfATemporaryAsAnRvalue) {
  auto const kind{Overload(
      [](KeyPress&&) { return 'r'; }, [](KeyPress const&) { return 'l'; },
      [](Tick&&) { return 'r'; }, [](Tick const&) { return 'l'; })};
  Event const named{Tick{1}};

  EXPECT_EQ(Event{Tick{1}}.visit(kind), 'r');
  EXPECT_EQ(Event{KeyPress{1}}.visit(kind), 'r');
  EXPECT_EQ(named.visit(kind), 'l');
}

// Tests a const rvalue, as a cast of a const variant gives, a kind of its own
// beside the const variant and the temporary.
TEST_F(VariantTest, VisitsAConstTemporaryWithAVisitorThatReturnsAValue) {
  Event const named{Tick{7}};

  uint32_t const ms{static_cast<Event const&&>(named).visit(
      Overload([](KeyPress const&) { return 0u; },
               [](Tick const& tick) { return tick.ms; }))};

  EXPECT_EQ(ms, 7u);
}

// Tests an equal message, another key of the same, and the same number in
// the other message, which must not compare equal either.
TEST_F(VariantTest, ComparesByAlternativeAndValue) {
  Event const press{KeyPress{3}};

  EXPECT_EQ(press, (Event{KeyPress{3}}));
  EXPECT_NE(press, (Event{KeyPress{4}}));
  EXPECT_NE(press, (Event{Tick{3}}));
  EXPECT_FALSE(press != (Event{KeyPress{3}}));
}

// What an == may give, as the standard asks of an alternative: no bool, but
// one it converts to. Of a Kind each, so that the == of two alternatives give
// two types, neither of which converts to the other. Implicit, as the
// conversion is what is tested (C-4).
template <int Kind>
struct Verdict {
  // NOLINTNEXTLINE(google-explicit-constructor)
  constexpr operator bool() const { return equal; }  // NOLINT(runtime/explicit)

  bool equal;
};
struct Length {
  friend constexpr Verdict<0> operator==(Length a, Length b) {
    return Verdict<0>{a.mm == b.mm};
  }

  uint16_t mm;
};
struct Weight {
  friend constexpr Verdict<1> operator==(Weight a, Weight b) {
    return Verdict<1>{a.g == b.g};
  }

  uint16_t g;
};
using Measure = variant<Length, Weight>;

// Tests the == and the != of such alternatives, when compiled and when
// running, though their two == give no type in common.
TEST_F(VariantTest, ComparesAlternativesWhoseEqualityGivesNoBool) {
  static_assert(Measure{Length{3}} == Measure{Length{3}});
  static_assert(Measure{Length{3}} != Measure{Length{4}});
  static_assert(Measure{Weight{3}} != Measure{Length{3}});

  Measure const weight{Weight{250}};

  EXPECT_EQ(weight, (Measure{Weight{250}}));
  EXPECT_NE(weight, (Measure{Weight{300}}));
  EXPECT_NE(weight, (Measure{Length{250}}));
}

// Tests an assignment of a value of the other alternative, which the
// variant then holds in place of the first.
TEST_F(VariantTest, TakesAnotherAlternativeWhenAssigned) {
  Event event{KeyPress{3}};

  event = Tick{20};

  EXPECT_TRUE(event.holds_alternative<Tick>());
  EXPECT_EQ(event.get_if<Tick>()->ms, 20u);
}

// Destroyed and made anew, as is an alternative that is not trivially
// copyable, and so no longer trivially copyable itself.
TEST_F(VariantTest, AssignsAnAlternativeThatCannotBeAssigned) {
  // Trivially copyable, but not assignable, as its key never changes: a
  // message as a sketch may write it, which the variant has to hold.
  struct Fixed {
    // FN-15: the const member is what the test is of; it lies in no class of
    // src/.
    // NOLINTNEXTLINE(cppcoreguidelines-avoid-const-or-ref-data-members)
    uint8_t const key;
  };
  // Trivially copyable only where each alternative is assignable as well, as
  // the compiler's assignment would be deleted otherwise.
  static_assert(std::is_trivially_copyable_v<Fixed>);
  static_assert(!std::is_trivially_copyable_v<variant<Fixed, KeyPress>>);

  variant<Fixed, KeyPress> message{KeyPress{1}};

  message = Fixed{2};

  EXPECT_EQ(message.get_if<Fixed>()->key, 2);
}

// A const alternative, held, copied, assigned over and made in place; read
// through a pointer to const.
TEST_F(VariantTest, HoldsAConstAlternative) {
  variant<uint8_t const, char> value{uint8_t{3}};
  variant<uint8_t const, char> const copy{value};

  value = 'x';
  value.emplace<uint8_t const>(uint8_t{4});

  EXPECT_EQ(*copy.get_if<uint8_t const>(), 3);
  EXPECT_EQ(*value.get_if<0>(), 4);
}

// visit() gives a const alternative out as declared, so that a visitor
// cannot write it.
TEST_F(VariantTest, VisitsAConstAlternativeAsDeclared) {
  variant<uint8_t const, char> constant{uint8_t{5}};
  auto const kind{
      Overload([](uint8_t const&) { return 'c'; }, [](uint8_t&) { return 'm'; },
               [](char const&) { return 'c'; }, [](char&) { return 'm'; })};

  char const seen{constant.visit(kind)};

  EXPECT_EQ(seen, 'c');
}

// Of a temporary, a const alternative is moved out as a const rvalue, never
// as one that could be moved from.
TEST_F(VariantTest, VisitsTheConstAlternativeOfATemporaryAsDeclared) {
  using Constant = variant<uint8_t const, char>;
  auto const kind{Overload(
      [](uint8_t const&&) { return 'c'; }, [](uint8_t&&) { return 'm'; },
      [](char const&&) { return 'c'; }, [](char&&) { return 'm'; })};
  Constant const named{uint8_t{5}};

  char const of_temporary{Constant{uint8_t{5}}.visit(kind)};
  char const of_const_temporary{
      static_cast<Constant const&&>(named).visit(kind)};

  EXPECT_EQ(of_temporary, 'c');
  EXPECT_EQ(of_const_temporary, 'c');
}

// Tests a const class that the variant copies by its constructor and
// destroys when another alternative is assigned over it.
TEST_F(VariantTest, HoldsAConstAlternativeThatIsNotTriviallyCopyable) {
  variant<Counted const, uint8_t> value{Counted{5}};
  variant<Counted const, uint8_t> const copy{value};

  value = uint8_t{1};

  EXPECT_EQ(Counted::alive, 1);
  EXPECT_EQ(copy.get_if<Counted const>()->value, 5);
}

// A copy constructor of its own and the compiler's assignment, which GCC
// calls deprecated where it is named (-Wdeprecated-copy of -Wextra): the
// variant must not name it, or a build with -Werror stops at a warning from
// inside the library.
// NOLINTNEXTLINE(cppcoreguidelines-special-member-functions): C-3, the case
struct Legacy {
  static inline int copies{0};

  explicit Legacy(int value_in) : value{value_in} {}
  Legacy(Legacy const& other) : value{other.value} { ++copies; }

  int value;
};

// Tests a copy of such a class, and an assignment of another alternative
// over the original, which leaves the copy as it was.
TEST_F(VariantTest, HoldsAnAlternativeWithTheCompilersAssignment) {
  variant<Legacy, uint8_t> value{Legacy{5}};
  int const copies_before{Legacy::copies};
  variant<Legacy, uint8_t> const copy{value};

  value = uint8_t{1};

  EXPECT_EQ(Legacy::copies, copies_before + 1);
  EXPECT_EQ(copy.get_if<Legacy>()->value, 5);
  EXPECT_EQ(*value.get_if<uint8_t>(), 1);
}

// Tests both messages pushed and popped in order, as an interrupt hands
// them to loop(), and the queue empty after them.
TEST_F(VariantTest, PassesThroughASpscQueue) {
  utl::spsc_queue<Event, 4> events;

  EXPECT_TRUE(events.push(KeyPress{3}).IsOk());
  EXPECT_TRUE(events.push(Tick{20}).IsOk());

  utl::optional<Event> const first{events.pop()};
  utl::optional<Event> const second{events.pop()};
  utl::optional<Event> const none{events.pop()};

  ASSERT_TRUE(first.HasValue());
  ASSERT_TRUE(second.HasValue());
  EXPECT_EQ(*first, (Event{KeyPress{3}}));
  EXPECT_EQ(*second, (Event{Tick{20}}));
  EXPECT_FALSE(none.HasValue());
}

// Tests a copy, made once by the constructor of the alternative, which
// lives on after the original holds another alternative.
TEST_F(VariantTest, CopiesAnAlternativeThatIsNotTriviallyCopyable) {
  Mixed original{Counted{5}};
  int const copies_before{Counted::copies};

  Mixed const copy{original};
  original = uint8_t{1};

  EXPECT_EQ(Counted::copies, copies_before + 1);
  EXPECT_EQ(Counted::alive, 1);
  EXPECT_EQ(copy.get_if<Counted>()->value, 5);
}

// Tests a move, made once by the move constructor of the alternative and
// never by its copy constructor.
TEST_F(VariantTest, MovesAnAlternativeThatIsNotTriviallyCopyable) {
  Mixed original{Counted{5}};
  int const copies_before{Counted::copies};
  int const moves_before{Counted::moves};

  Mixed const moved{static_cast<Mixed&&>(original)};

  EXPECT_EQ(Counted::moves, moves_before + 1);
  EXPECT_EQ(Counted::copies, copies_before);
  EXPECT_EQ(moved.get_if<Counted>()->value, 5);
}

// Tests a move of an alternative whose copy constructor is deleted, which
// the move must not name.
TEST_F(VariantTest, MovesAnAlternativeThatCannotBeCopied) {
  variant<uint8_t, MovedOnly> original{MovedOnly{5}};

  variant<uint8_t, MovedOnly> const moved{
      static_cast<variant<uint8_t, MovedOnly>&&>(original)};

  EXPECT_EQ(moved.get_if<MovedOnly>()->key, 5);
}

// Tests a move of an alternative whose move constructor is deleted, which
// the variant makes by its copy constructor instead.
TEST_F(VariantTest, CopiesAnAlternativeThatCannotBeMovedWhenMoved) {
  CopiedOnly const five{5};
  variant<uint8_t, CopiedOnly> original{five};

  variant<uint8_t, CopiedOnly> const moved{
      static_cast<variant<uint8_t, CopiedOnly>&&>(original)};

  EXPECT_EQ(moved.get_if<CopiedOnly>()->key, 5);
}

// Tests a number assigned over a class, whose destructor the variant must
// call before the number takes its bytes.
TEST_F(VariantTest, DestroysTheAlternativeItHeldWhenAssigned) {
  Mixed value{Counted{5}};
  Mixed const number{uint8_t{2}};

  value = number;

  EXPECT_EQ(Counted::alive, 0);
  EXPECT_EQ(*value.get_if<uint8_t>(), 2);
}

// Tests a class assigned from another variant over a number, which the
// variant makes anew by its copy constructor.
TEST_F(VariantTest, CopiesTheAlternativeOfAnotherWhenAssigned) {
  Mixed value{uint8_t{2}};
  Mixed const counted{Counted{5}};
  int const copies_before{Counted::copies};

  value = counted;

  EXPECT_EQ(Counted::copies, copies_before + 1);
  EXPECT_EQ(Counted::alive, 2);
  EXPECT_EQ(value.get_if<Counted>()->value, 5);
}

// Tests a move assignment of a class that has no assignment of its own,
// which the variant makes anew by its move constructor, without a copy.
TEST_F(VariantTest, MovesTheAlternativeOfAnotherWhenAssigned) {
  Mixed value{Counted{5}};
  Mixed counted{Counted{6}};
  int const copies_before{Counted::copies};
  int const moves_before{Counted::moves};

  value = static_cast<Mixed&&>(counted);

  EXPECT_EQ(Counted::moves, moves_before + 1);
  EXPECT_EQ(Counted::copies, copies_before);
  EXPECT_EQ(Counted::alive, 2);
  EXPECT_EQ(value.get_if<Counted>()->value, 6);
}

// Tests a copy assignment where both hold the class, which has no
// assignment, so that the variant destroys its own and copies the other.
TEST_F(VariantTest, CopiesTheAlternativeOfTheSameTypeWhenAssigned) {
  Mixed value{Counted{5}};
  Mixed const other{Counted{6}};
  int const copies_before{Counted::copies};

  value = other;

  EXPECT_EQ(Counted::copies, copies_before + 1);
  EXPECT_EQ(Counted::alive, 2);
  EXPECT_EQ(value.get_if<Counted>()->value, 6);
}

// Tests the == of a class held, and the same number in the other
// alternative, which is not equal.
TEST_F(VariantTest, ComparesAlternativesThatAreNotTriviallyCopyable) {
  Mixed const five{Counted{5}};

  EXPECT_EQ(five, (Mixed{Counted{5}}));
  EXPECT_NE(five, (Mixed{Counted{6}}));
  EXPECT_NE(five, (Mixed{uint8_t{5}}));
}

// The least: one alternative, which it always holds.
TEST_F(VariantTest, CopiesASingleAlternative) {
  variant<Counted> one{Counted{5}};

  variant<Counted> const copy{one};
  one = variant<Counted>{Counted{6}};

  EXPECT_EQ(copy, (variant<Counted>{Counted{5}}));
  EXPECT_EQ(Counted::alive, 2);
}

// Tests an assignment where the one alternative is held on both sides,
// which replaces the value and leaves one of it alive.
TEST_F(VariantTest, AssignsASingleAlternative) {
  variant<Counted> one{Counted{5}};

  one = variant<Counted>{Counted{6}};

  EXPECT_EQ(one.index(), 0u);
  EXPECT_EQ(one.get_if<Counted>()->value, 6);
  EXPECT_EQ(Counted::alive, 1);
}

// Tests a visitor of one lambda, as a variant of one alternative needs no
// more.
TEST_F(VariantTest, VisitsASingleAlternative) {
  variant<Counted> const one{Counted{5}};

  int const seen{
      one.visit([](Counted const& counted) { return counted.value; })};

  EXPECT_EQ(seen, 5);
}

// Tests a copy and a move assignment from itself, which must not destroy
// the value before reading it.
TEST_F(VariantTest, KeepsItsAlternativeWhenAssignedItself) {
  Mixed value{Counted{5}};
  Mixed& same{value};

  value = same;
  value = static_cast<Mixed&&>(same);

  EXPECT_EQ(value.get_if<Counted>()->value, 5);
  EXPECT_EQ(Counted::alive, 1);
}

// Tests a visitor on a class held, beside a lambda of the number it does
// not hold.
TEST_F(VariantTest, VisitsAnAlternativeThatIsNotTriviallyCopyable) {
  Mixed const value{Counted{5}};

  int const seen{value.visit(
      Overload([](uint8_t number) { return 0 + number; },
               [](Counted const& counted) { return counted.value; }))};

  EXPECT_EQ(seen, 5);
}

// Tests emplace() by index over the other message, which returns a
// reference to the value made in the variant.
TEST_F(VariantTest, EmplaceMakesTheAlternativeAtAnIndex) {
  Event event{KeyPress{3}};

  Tick const& tick{event.emplace<1>(Tick{20})};

  EXPECT_EQ(event.index(), 1u);
  EXPECT_EQ(&tick, event.get_if<1>());
  EXPECT_EQ(tick.ms, 20u);
}

// Tests emplace() by type of a class that is neither copied nor moved,
// made in place of its two arguments.
TEST_F(VariantTest, EmplaceMakesTheAlternativeOfATypeFromItsArguments) {
  variant<uint8_t, Pinned> spot;

  Pinned const& pinned{spot.emplace<Pinned>(KeyPress{2}, Tick{3})};

  EXPECT_TRUE(spot.holds_alternative<Pinned>());
  EXPECT_EQ(&pinned, spot.get_if<Pinned>());
  EXPECT_EQ(pinned.press.key, 2);
  EXPECT_EQ(pinned.tick.ms, 3u);
}

// Tests emplace() without arguments over the other message, which leaves
// a 0 and not what its bytes held.
TEST_F(VariantTest, EmplaceValueInitializesWithoutArguments) {
  Event event{Tick{20}};

  event.emplace<KeyPress>();

  EXPECT_EQ(event.get_if<KeyPress>()->key, 0);
}

// Tests emplace() of a number over a class, whose destructor it calls
// first.
TEST_F(VariantTest, EmplaceDestroysTheAlternativeItHeld) {
  Mixed value{Counted{5}};

  value.emplace<uint8_t>(uint8_t{7});

  EXPECT_EQ(Counted::alive, 0);
  EXPECT_EQ(*value.get_if<uint8_t>(), 7);
}

// Tests emplace() of the class already held, which destroys the old value
// before it makes the new one in its place.
TEST_F(VariantTest, EmplaceReplacesAnAlternativeOfTheSameType) {
  Mixed value{Counted{5}};

  value.emplace<Counted>(6);

  EXPECT_EQ(Counted::alive, 1);
  EXPECT_EQ(value.get_if<Counted>()->value, 6);
}

// Tests a monostate when compiled: no value, one byte, and in a variant of a
// byte no more than the index beside it.
TEST(MonostateTest, TakesOneByteOfNoValue) {
  static_assert(sizeof(monostate) == 1);
  static_assert(std::is_trivially_copyable_v<monostate>);
  static_assert(sizeof(variant<monostate, uint8_t>) == 2);
}

// Tests two monostates, which have no value to differ in, when compiled too.
TEST(MonostateTest, EqualsEveryOther) {
  static_assert(monostate{} == monostate{});
  static_assert(!(monostate{} != monostate{}));

  monostate const a;
  monostate const b;

  EXPECT_TRUE(a == b);
  EXPECT_FALSE(a != b);
}

// Empty by default: no message yet.
TEST_F(VariantTest, HoldsAMonostateFirstByDefault) {
  variant<monostate, KeyPress, Tick> const event;

  EXPECT_TRUE(event.holds_alternative<monostate>());
  EXPECT_NE(event.get_if<monostate>(), nullptr);
}

// The first type that has no default constructor, behind a monostate.
TEST_F(VariantTest, MakesTypesWithoutADefaultConstructorDefaultConstructible) {
  variant<monostate, Pinned> const spot;

  EXPECT_EQ(spot.index(), 0u);
  EXPECT_EQ(spot.get_if<Pinned>(), nullptr);
}

// Tests two variants without a message, which are equal, and one with a
// message, which is not.
TEST_F(VariantTest, ComparesTwoThatHoldAMonostateEqual) {
  variant<monostate, KeyPress> const none;
  variant<monostate, KeyPress> const press{KeyPress{3}};

  EXPECT_EQ(none, (variant<monostate, KeyPress>{}));
  EXPECT_NE(none, press);
}

// Tests a visitor with a lambda of the monostate, which a variant without
// a message reaches.
TEST_F(VariantTest, VisitsAMonostate) {
  variant<monostate, KeyPress> const none;

  uint8_t const seen{
      none.visit(Overload([](monostate) { return uint8_t{0xff}; },
                          [](KeyPress const& press) { return press.key; }))};

  EXPECT_EQ(seen, 0xff);
}

}  // namespace
}  // namespace utl_test
