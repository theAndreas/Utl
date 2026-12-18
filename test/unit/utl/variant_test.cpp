// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// variant: one value of several types.

#include <gtest/gtest.h>
#include <utl/inplace_function.h>
#include <utl/optional.h>
#include <utl/spsc_queue.h>
#include <utl/string_view.h>

#include <cstdint>
#include <type_traits>

#include "test/support/fixtures/unit/utl/variant_fixture.h"

namespace utl_test {
namespace {

/*!
 * Test that two variants take, as the compiler sees their size, one byte beside
 * their largest alternative, for the RAM each takes on the AVR.
 */
TEST_F(VariantTest, TakesOneByteBesideItsLargestAlternative) {
  // An index of 1 byte beside the largest alternative.
  static_assert(sizeof(variant<uint8_t, uint16_t>) == 4);
  static_assert(sizeof(Event) == 8);
}

/*!
 * Test that a variant of trivially copyable alternatives is trivially copyable
 * and one of an alternative that is not trivially copyable is not, as the
 * compiler sees them.
 */
TEST_F(VariantTest, IsTriviallyCopyableWhereEveryAlternativeIs) {
  // Trivially copyable when every alternative is, so that a spsc_queue takes
  // it.
  static_assert(std::is_trivially_copyable_v<Event>);
  static_assert(std::is_trivially_destructible_v<Event>);
  static_assert(!std::is_trivially_copyable_v<Mixed>);
  static_assert(!std::is_trivially_destructible_v<Mixed>);
}

/*!
 * Test that an alternative neither copied nor moved, one only moved and one
 * only copied each leave their mark on the traits of the variant.
 */
TEST_F(VariantTest, CopiesAndMovesOnlyWhereEveryAlternativeCan) {
  /*
   * Copied only where each alternative is, and moved where each is, or else
   * copied, so that a trait, as a container asks it, tells the truth; assigned
   * likewise, as assigning destroys one and makes the other.
   */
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

/*!
 * Test that a constant variant is made, asked, compared and visited when
 * compiled, as each of these functions is constexpr.
 */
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

/*!
 * Test that a variant made without a value holds a 0 of its first alternative,
 * and not what its bytes held before.
 */
TEST_F(VariantTest, HoldsTheFirstAlternativeValueInitializedByDefault) {
  // Of an alternative that is not trivially copyable, so that the compiler
  // makes it when running, as a test of coverage counts it, and not before.
  Mixed const value;

  EXPECT_EQ(value.index(), 0u);
  ASSERT_NE(value.get_if<uint8_t>(), nullptr);
  EXPECT_EQ(*value.get_if<uint8_t>(), 0);
}

/*!
 * Test that index() and holds_alternative() tell a variant of either message
 * apart.
 */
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

/*!
 * Test that a uint16_t, which the uint8_t would narrow, goes to the uint32_t,
 * and that a bool goes to the bool and not to the int32_t.
 */
TEST_F(VariantTest, ChoosesTheAlternativeAsAnOverloadWould) {
  variant<uint8_t, uint32_t> const widened{uint16_t{300}};
  variant<int32_t, bool> const exact{true};

  EXPECT_TRUE(widened.holds_alternative<uint32_t>());
  EXPECT_EQ(*widened.get_if<uint32_t>(), 300u);
  EXPECT_TRUE(exact.holds_alternative<bool>());
}

/*!
 * Test that the overload an alternative would be and the narrowing decide, when
 * compiled, which values make a variant and which do not.
 */
TEST_F(VariantTest, IsMadeOnlyOfAValueThatConvertsWithoutNarrowing) {
  /*
   * Made of a value only where one alternative takes it as an overload would,
   * and none narrows it: an int16_t makes the int32_t of a variant of a
   * uint8_t and an int32_t, as it would narrow to the uint8_t; an int32_t
   * makes neither of a uint8_t and a uint16_t; and a uint8_t neither message,
   * as neither converts from it, though either can be made of it in braces.
   */
  static_assert(std::is_constructible_v<variant<uint8_t, int32_t>, int16_t>);
  static_assert(!std::is_constructible_v<variant<uint8_t, uint16_t>, int32_t>);
  static_assert(!std::is_constructible_v<Event, uint8_t>);
  static_assert(!std::is_convertible_v<Event, KeyPress>);
}

/*!
 * Test that a pointer makes no bool, as in C++20: a text makes the string_view
 * and a function the inplace_function, though either is a pointer that converts
 * to a bool. SelfCheck shows it on avr-gcc 7.3, which alone would take the
 * bool.
 */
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

/*!
 * Test that a class goes to the alternative it converts to, never to the bool.
 */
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

/*!
 * Test that a bool alternative, when compiled, takes the values that do not
 * narrow to it and refuses those that would.
 */
TEST_F(VariantTest, MakesABoolOnlyOfWhatDoesNotNarrowToIt) {
  enum class Level : uint8_t { kLow, kHigh };

  // Not of floating point, which narrows to bool since C++11, but not to
  // avr-gcc 7.3, a bug of GCC fixed in GCC 10.
  static_assert(!std::is_constructible_v<variant<bool, KeyPress>, float>);
  // A bool, an integer or an enum it still takes, where it does not narrow.
  static_assert(std::is_constructible_v<variant<bool, Level>, bool>);
  static_assert(!std::is_constructible_v<variant<bool, Level>, int>);
}

/*!
 * Test that a variant takes a vector of GCC and clang, an odd type of no class
 * and no number, alone among the alternatives and beside a bool, where the rule
 * of the bool looks at it.
 */
TEST_F(VariantTest, TakesAnOddTypeBesideABoolOrNot) {
  Lanes const lanes{1, 2, 3, 4};

  variant<Lanes, char const*> const alone{lanes};
  variant<bool, Lanes> const beside{lanes};

  EXPECT_EQ(alone.index(), 0u);
  EXPECT_EQ(beside.index(), 1u);
}

/*!
 * Test that a pointer by type and one by index are the same, and that a write
 * through the one is what the other then reads.
 */
TEST_F(VariantTest, GivesTheAlternativeByTypeOrIndex) {
  Event press{KeyPress{3}};

  ASSERT_NE(press.get_if<KeyPress>(), nullptr);
  EXPECT_EQ(press.get_if<KeyPress>()->key, 3);
  EXPECT_EQ(press.get_if<0>(), press.get_if<KeyPress>());
  press.get_if<0>()->key = 4;
  EXPECT_EQ(press.get_if<KeyPress>()->key, 4);
}

/*!
 * Test that the alternative not held gives null, by type and by index, of
 * either message and through a const reference, so that a caller can ask before
 * reading.
 */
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

/*!
 * Test that get() returns a copy of the alternative held, by type and by index,
 * of a named variant and of a temporary, whose copy outlives it.
 */
TEST_F(VariantTest, GetReturnsACopyOfTheAlternative) {
  Event const tick{Tick{1000}};

  EXPECT_EQ(tick.get<Tick>().ValueOr(Tick{0}).ms, 1000u);
  EXPECT_EQ(tick.get<1>().ValueOr(Tick{0}).ms, 1000u);
  EXPECT_EQ(Event{KeyPress{7}}.get<KeyPress>().ValueOr(KeyPress{0}).key, 7);
}

/*!
 * Test that get() of the alternative not held, by type and by index, gives the
 * error, as there is no value to give.
 */
TEST_F(VariantTest, GetReturnsWrongAlternativeForAnother) {
  Event const tick{Tick{1000}};

  EXPECT_EQ(tick.get<KeyPress>().status(), VariantError::kWrongAlternative);
  EXPECT_EQ(tick.get<0>().status(), VariantError::kWrongAlternative);
}

/*!
 * Test that one visitor on either message reaches the lambda of each, and that
 * visit() returns what that lambda returns.
 */
TEST_F(VariantTest, VisitCallsTheVisitorWithTheAlternative) {
  auto const describe{Overload([](KeyPress const& press) { return press.key; },
                               [](Tick const&) { return uint8_t{0xff}; })};
  Event const press{KeyPress{3}};
  Event const tick{Tick{1000}};

  EXPECT_EQ(press.visit(describe), 3);
  EXPECT_EQ(tick.visit(describe), 0xff);
}

/*!
 * Test that a visitor that takes the alternative by reference changes it in the
 * variant, not in a copy.
 */
TEST_F(VariantTest, VisitGivesAVisitorTheAlternativeToChange) {
  Event tick{Tick{1000}};

  tick.visit(Overload([](KeyPress& press) { press.key = 0; },
                      [](Tick& value) { value.ms += 5; }));

  EXPECT_EQ(tick.get_if<Tick>()->ms, 1005u);
}

/*!
 * Test that a write through a reference into the alternative, which a visitor
 * returns, reaches the variant, and not the lambda of the other.
 */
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

/*!
 * Test that the alternative of a temporary of either message is given as an
 * rvalue, which a visitor may move from, and that of a named variant not.
 */
TEST_F(VariantTest, VisitGivesTheAlternativeOfATemporaryAsAnRvalue) {
  auto const kind{Overload(
      [](KeyPress&&) { return 'r'; }, [](KeyPress const&) { return 'l'; },
      [](Tick&&) { return 'r'; }, [](Tick const&) { return 'l'; })};
  Event const named{Tick{1}};

  EXPECT_EQ(Event{Tick{1}}.visit(kind), 'r');
  EXPECT_EQ(Event{KeyPress{1}}.visit(kind), 'r');
  EXPECT_EQ(named.visit(kind), 'l');
}

/*!
 * Test that a const rvalue, as a cast of a const variant gives, is visited, a
 * kind of its own beside the const variant and the temporary.
 */
TEST_F(VariantTest, VisitsAConstTemporaryWithAVisitorThatReturnsAValue) {
  Event const named{Tick{7}};

  uint32_t const ms{static_cast<Event const&&>(named).visit(
      Overload([](KeyPress const&) { return 0u; },
               [](Tick const& tick) { return tick.ms; }))};

  EXPECT_EQ(ms, 7u);
}

/*!
 * Test that an equal message compares equal, and that another key of the same
 * and the same number in the other message do not.
 */
TEST_F(VariantTest, ComparesByAlternativeAndValue) {
  Event const press{KeyPress{3}};

  EXPECT_EQ(press, (Event{KeyPress{3}}));
  EXPECT_NE(press, (Event{KeyPress{4}}));
  EXPECT_NE(press, (Event{Tick{3}}));
  EXPECT_FALSE(press != (Event{KeyPress{3}}));
}

/*!
 * Test that == and != compare alternatives whose == gives no bool but a type
 * that converts to one, when compiled and when running, though their two ==
 * give no type in common.
 */
TEST_F(VariantTest, ComparesAlternativesWhoseEqualityGivesNoBool) {
  static_assert(Measure{MeasuredLength{3}} == Measure{MeasuredLength{3}});
  static_assert(Measure{MeasuredLength{3}} != Measure{MeasuredLength{4}});
  static_assert(Measure{MeasuredWeight{3}} != Measure{MeasuredLength{3}});

  Measure const weight{MeasuredWeight{250}};

  EXPECT_EQ(weight, (Measure{MeasuredWeight{250}}));
  EXPECT_NE(weight, (Measure{MeasuredWeight{300}}));
  EXPECT_NE(weight, (Measure{MeasuredLength{250}}));
}

/*!
 * Test that a variant assigned a value of the other alternative then holds it
 * in place of the first.
 */
TEST_F(VariantTest, TakesAnotherAlternativeWhenAssigned) {
  Event event{KeyPress{3}};

  event = Tick{20};

  EXPECT_TRUE(event.holds_alternative<Tick>());
  EXPECT_EQ(event.get_if<Tick>()->ms, 20u);
}

/*!
 * Test that an alternative that cannot be assigned is destroyed and made anew,
 * as is one that is not trivially copyable, and so the variant is no longer
 * trivially copyable itself.
 */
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

/*!
 * Test that a const alternative is held, copied, assigned over and made in
 * place, and read through a pointer to const.
 */
TEST_F(VariantTest, HoldsAConstAlternative) {
  variant<uint8_t const, char> value{uint8_t{3}};
  variant<uint8_t const, char> const copy{value};

  value = 'x';
  value.emplace<uint8_t const>(uint8_t{4});

  EXPECT_EQ(*copy.get_if<uint8_t const>(), 3);
  EXPECT_EQ(*value.get_if<0>(), 4);
}

/*!
 * Test that visit() gives a const alternative out as declared, so that a
 * visitor cannot write it.
 */
TEST_F(VariantTest, VisitsAConstAlternativeAsDeclared) {
  variant<uint8_t const, char> constant{uint8_t{5}};
  auto const kind{
      Overload([](uint8_t const&) { return 'c'; }, [](uint8_t&) { return 'm'; },
               [](char const&) { return 'c'; }, [](char&) { return 'm'; })};

  char const seen{constant.visit(kind)};

  EXPECT_EQ(seen, 'c');
}

/*!
 * Test that the const alternative of a temporary is moved out as a const
 * rvalue, never as one that could be moved from.
 */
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

/*!
 * Test that the variant copies a const class by its constructor, and destroys
 * it when another alternative is assigned over it.
 */
TEST_F(VariantTest, HoldsAConstAlternativeThatIsNotTriviallyCopyable) {
  variant<CountedAlternative const, uint8_t> value{CountedAlternative{5}};
  variant<CountedAlternative const, uint8_t> const copy{value};

  value = uint8_t{1};

  EXPECT_EQ(CountedAlternative::alive, 1);
  EXPECT_EQ(copy.get_if<CountedAlternative const>()->value, 5);
}

/*!
 * Test that a class with a copy constructor of its own and the compiler's
 * assignment, which the variant must not name, is copied, and that an
 * assignment of another alternative over the original leaves the copy as it
 * was.
 */
TEST_F(VariantTest, HoldsAnAlternativeWithTheCompilersAssignment) {
  variant<LegacyCopyable, uint8_t> value{LegacyCopyable{5}};
  int const copies_before{LegacyCopyable::copies};
  variant<LegacyCopyable, uint8_t> const copy{value};

  value = uint8_t{1};

  EXPECT_EQ(LegacyCopyable::copies, copies_before + 1);
  EXPECT_EQ(copy.get_if<LegacyCopyable>()->value, 5);
  EXPECT_EQ(*value.get_if<uint8_t>(), 1);
}

/*!
 * Test that both messages are pushed and popped in order, as an interrupt hands
 * them to loop(), and that the queue is empty after them.
 */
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

/*!
 * Test that a copy is made once, by the constructor of the alternative, and
 * lives on after the original holds another alternative.
 */
TEST_F(VariantTest, CopiesAnAlternativeThatIsNotTriviallyCopyable) {
  Mixed original{CountedAlternative{5}};
  int const copies_before{CountedAlternative::copies};

  Mixed const copy{original};
  original = uint8_t{1};

  EXPECT_EQ(CountedAlternative::copies, copies_before + 1);
  EXPECT_EQ(CountedAlternative::alive, 1);
  EXPECT_EQ(copy.get_if<CountedAlternative>()->value, 5);
}

/*!
 * Test that a move is made once, by the move constructor of the alternative,
 * and never by its copy constructor.
 */
TEST_F(VariantTest, MovesAnAlternativeThatIsNotTriviallyCopyable) {
  Mixed original{CountedAlternative{5}};
  int const copies_before{CountedAlternative::copies};
  int const moves_before{CountedAlternative::moves};

  Mixed const moved{static_cast<Mixed&&>(original)};

  EXPECT_EQ(CountedAlternative::moves, moves_before + 1);
  EXPECT_EQ(CountedAlternative::copies, copies_before);
  EXPECT_EQ(moved.get_if<CountedAlternative>()->value, 5);
}

/*!
 * Test that a move of an alternative whose copy constructor is deleted does not
 * name it.
 */
TEST_F(VariantTest, MovesAnAlternativeThatCannotBeCopied) {
  variant<uint8_t, MovedOnly> original{MovedOnly{5}};

  variant<uint8_t, MovedOnly> const moved{
      static_cast<variant<uint8_t, MovedOnly>&&>(original)};

  EXPECT_EQ(moved.get_if<MovedOnly>()->key, 5);
}

/*!
 * Test that a move of an alternative whose move constructor is deleted is made
 * by its copy constructor instead.
 */
TEST_F(VariantTest, CopiesAnAlternativeThatCannotBeMovedWhenMoved) {
  CopiedOnly const five{5};
  variant<uint8_t, CopiedOnly> original{five};

  variant<uint8_t, CopiedOnly> const moved{
      static_cast<variant<uint8_t, CopiedOnly>&&>(original)};

  EXPECT_EQ(moved.get_if<CopiedOnly>()->key, 5);
}

/*!
 * Test that the variant calls the destructor of a class that a number is
 * assigned over before the number takes its bytes.
 */
TEST_F(VariantTest, DestroysTheAlternativeItHeldWhenAssigned) {
  Mixed value{CountedAlternative{5}};
  Mixed const number{uint8_t{2}};

  value = number;

  EXPECT_EQ(CountedAlternative::alive, 0);
  EXPECT_EQ(*value.get_if<uint8_t>(), 2);
}

/*!
 * Test that a class assigned from another variant over a number is made anew by
 * its copy constructor.
 */
TEST_F(VariantTest, CopiesTheAlternativeOfAnotherWhenAssigned) {
  Mixed value{uint8_t{2}};
  Mixed const counted{CountedAlternative{5}};
  int const copies_before{CountedAlternative::copies};

  value = counted;

  EXPECT_EQ(CountedAlternative::copies, copies_before + 1);
  EXPECT_EQ(CountedAlternative::alive, 2);
  EXPECT_EQ(value.get_if<CountedAlternative>()->value, 5);
}

/*!
 * Test that a move assignment of a class that has no assignment of its own
 * makes it anew by its move constructor, without a copy.
 */
TEST_F(VariantTest, MovesTheAlternativeOfAnotherWhenAssigned) {
  Mixed value{CountedAlternative{5}};
  Mixed counted{CountedAlternative{6}};
  int const copies_before{CountedAlternative::copies};
  int const moves_before{CountedAlternative::moves};

  value = static_cast<Mixed&&>(counted);

  EXPECT_EQ(CountedAlternative::moves, moves_before + 1);
  EXPECT_EQ(CountedAlternative::copies, copies_before);
  EXPECT_EQ(CountedAlternative::alive, 2);
  EXPECT_EQ(value.get_if<CountedAlternative>()->value, 6);
}

/*!
 * Test that a copy assignment where both hold the class, which has no
 * assignment, destroys its own and copies the other.
 */
TEST_F(VariantTest, CopiesTheAlternativeOfTheSameTypeWhenAssigned) {
  Mixed value{CountedAlternative{5}};
  Mixed const other{CountedAlternative{6}};
  int const copies_before{CountedAlternative::copies};

  value = other;

  EXPECT_EQ(CountedAlternative::copies, copies_before + 1);
  EXPECT_EQ(CountedAlternative::alive, 2);
  EXPECT_EQ(value.get_if<CountedAlternative>()->value, 6);
}

/*!
 * Test that == compares a class held by its value, and that the same number in
 * the other alternative is not equal.
 */
TEST_F(VariantTest, ComparesAlternativesThatAreNotTriviallyCopyable) {
  Mixed const five{CountedAlternative{5}};

  EXPECT_EQ(five, (Mixed{CountedAlternative{5}}));
  EXPECT_NE(five, (Mixed{CountedAlternative{6}}));
  EXPECT_NE(five, (Mixed{uint8_t{5}}));
}

/*!
 * Test that a variant of the least, one alternative, which it always holds, is
 * copied, and that the copy keeps its value when the original is assigned
 * another.
 */
TEST_F(VariantTest, CopiesASingleAlternative) {
  variant<CountedAlternative> one{CountedAlternative{5}};

  variant<CountedAlternative> const copy{one};
  one = variant<CountedAlternative>{CountedAlternative{6}};

  EXPECT_EQ(copy, (variant<CountedAlternative>{CountedAlternative{5}}));
  EXPECT_EQ(CountedAlternative::alive, 2);
}

/*!
 * Test that an assignment where the one alternative is held on both sides
 * replaces the value and leaves one of it alive.
 */
TEST_F(VariantTest, AssignsASingleAlternative) {
  variant<CountedAlternative> one{CountedAlternative{5}};

  one = variant<CountedAlternative>{CountedAlternative{6}};

  EXPECT_EQ(one.index(), 0u);
  EXPECT_EQ(one.get_if<CountedAlternative>()->value, 6);
  EXPECT_EQ(CountedAlternative::alive, 1);
}

/*!
 * Test that a visitor of one lambda visits a variant of one alternative, which
 * needs no more.
 */
TEST_F(VariantTest, VisitsASingleAlternative) {
  variant<CountedAlternative> const one{CountedAlternative{5}};

  int const seen{one.visit(
      [](CountedAlternative const& counted) { return counted.value; })};

  EXPECT_EQ(seen, 5);
}

/*!
 * Test that a copy and a move assignment from itself do not destroy the value
 * before reading it.
 */
TEST_F(VariantTest, KeepsItsAlternativeWhenAssignedItself) {
  Mixed value{CountedAlternative{5}};
  Mixed& same{value};

  value = same;
  value = static_cast<Mixed&&>(same);

  EXPECT_EQ(value.get_if<CountedAlternative>()->value, 5);
  EXPECT_EQ(CountedAlternative::alive, 1);
}

/*!
 * Test that a visitor reaches a class held, beside a lambda of the number it
 * does not hold.
 */
TEST_F(VariantTest, VisitsAnAlternativeThatIsNotTriviallyCopyable) {
  Mixed const value{CountedAlternative{5}};

  int const seen{value.visit(Overload(
      [](uint8_t number) { return 0 + number; },
      [](CountedAlternative const& counted) { return counted.value; }))};

  EXPECT_EQ(seen, 5);
}

/*!
 * Test that emplace() by index over the other message returns a reference to
 * the value made in the variant.
 */
TEST_F(VariantTest, EmplaceMakesTheAlternativeAtAnIndex) {
  Event event{KeyPress{3}};

  Tick const& tick{event.emplace<1>(Tick{20})};

  EXPECT_EQ(event.index(), 1u);
  EXPECT_EQ(&tick, event.get_if<1>());
  EXPECT_EQ(tick.ms, 20u);
}

/*!
 * Test that emplace() by type makes a class that is neither copied nor moved in
 * place, of its two arguments.
 */
TEST_F(VariantTest, EmplaceMakesTheAlternativeOfATypeFromItsArguments) {
  variant<uint8_t, Pinned> spot;

  Pinned const& pinned{spot.emplace<Pinned>(KeyPress{2}, Tick{3})};

  EXPECT_TRUE(spot.holds_alternative<Pinned>());
  EXPECT_EQ(&pinned, spot.get_if<Pinned>());
  EXPECT_EQ(pinned.press.key, 2);
  EXPECT_EQ(pinned.tick.ms, 3u);
}

/*!
 * Test that emplace() without arguments over the other message leaves a 0, and
 * not what its bytes held.
 */
TEST_F(VariantTest, EmplaceValueInitializesWithoutArguments) {
  Event event{Tick{20}};

  event.emplace<KeyPress>();

  EXPECT_EQ(event.get_if<KeyPress>()->key, 0);
}

/*!
 * Test that emplace() of a number over a class calls its destructor first.
 */
TEST_F(VariantTest, EmplaceDestroysTheAlternativeItHeld) {
  Mixed value{CountedAlternative{5}};

  value.emplace<uint8_t>(uint8_t{7});

  EXPECT_EQ(CountedAlternative::alive, 0);
  EXPECT_EQ(*value.get_if<uint8_t>(), 7);
}

/*!
 * Test that emplace() of the class already held destroys the old value before
 * it makes the new one in its place.
 */
TEST_F(VariantTest, EmplaceReplacesAnAlternativeOfTheSameType) {
  Mixed value{CountedAlternative{5}};

  value.emplace<CountedAlternative>(6);

  EXPECT_EQ(CountedAlternative::alive, 1);
  EXPECT_EQ(value.get_if<CountedAlternative>()->value, 6);
}

/*!
 * Test that a monostate, as the compiler sees it, has no value and one byte,
 * and in a variant of a byte takes no more than the index beside it.
 */
TEST(MonostateTest, TakesOneByteOfNoValue) {
  static_assert(sizeof(monostate) == 1);
  static_assert(std::is_trivially_copyable_v<monostate>);
  static_assert(sizeof(variant<monostate, uint8_t>) == 2);
}

/*!
 * Test that two monostates, which have no value to differ in, are equal, when
 * compiled too.
 */
TEST(MonostateTest, EqualsEveryOther) {
  static_assert(monostate{} == monostate{});
  static_assert(!(monostate{} != monostate{}));

  monostate const a;
  monostate const b;

  EXPECT_TRUE(a == b);
  EXPECT_FALSE(a != b);
}

/*!
 * Test that a variant with a monostate first is empty by default: no message
 * yet.
 */
TEST_F(VariantTest, HoldsAMonostateFirstByDefault) {
  variant<monostate, KeyPress, Tick> const event;

  EXPECT_TRUE(event.holds_alternative<monostate>());
  EXPECT_NE(event.get_if<monostate>(), nullptr);
}

/*!
 * Test that a variant whose first type has no default constructor is made by
 * default behind a monostate.
 */
TEST_F(VariantTest, MakesTypesWithoutADefaultConstructorDefaultConstructible) {
  variant<monostate, Pinned> const spot;

  EXPECT_EQ(spot.index(), 0u);
  EXPECT_EQ(spot.get_if<Pinned>(), nullptr);
}

/*!
 * Test that two variants without a message are equal, and that one with a
 * message is not.
 */
TEST_F(VariantTest, ComparesTwoThatHoldAMonostateEqual) {
  variant<monostate, KeyPress> const none;
  variant<monostate, KeyPress> const press{KeyPress{3}};

  EXPECT_EQ(none, (variant<monostate, KeyPress>{}));
  EXPECT_NE(none, press);
}

/*!
 * Test that a variant without a message reaches the lambda of the monostate in
 * a visitor.
 */
TEST_F(VariantTest, VisitsAMonostate) {
  variant<monostate, KeyPress> const none;

  uint8_t const seen{
      none.visit(Overload([](monostate) { return uint8_t{0xff}; },
                          [](KeyPress const& press) { return press.key; }))};

  EXPECT_EQ(seen, 0xff);
}

}  // namespace
}  // namespace utl_test
