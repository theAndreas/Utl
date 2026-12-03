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

namespace utl_test {
namespace {

using utl::monostate;
using utl::Overload;
using utl::variant;
using utl::VariantError;

// Two messages, as an interrupt hands them to loop().
struct KeyPress {
  friend constexpr bool operator==(KeyPress a, KeyPress b) {
    return a.key == b.key;
  }

  uint8_t key;
};

struct Tick {
  friend constexpr bool operator==(Tick a, Tick b) { return a.ms == b.ms; }

  uint32_t ms;
};

using Event = variant<KeyPress, Tick>;

// Trivially copyable, but not assignable, as its key never changes: a
// message as a sketch may write it, which the variant has to hold.
struct Fixed {
  // FN-15: the const member is what the test is of; it lies in no class of
  // src/.
  // NOLINTNEXTLINE(cppcoreguidelines-avoid-const-or-ref-data-members)
  uint8_t const key;
};

// An alternative that is not trivially copyable, and counts how many of it
// live and how each came to be, so that a test sees every copy, move and
// destruction a variant makes.
struct Counted {
  static int alive;
  static int copies;
  static int moves;

  explicit Counted(int value_in) : value{value_in} { ++alive; }
  Counted(Counted const& other) : value{other.value} {
    ++alive;
    ++copies;
  }
  Counted(Counted&& other) noexcept : value{other.value} {
    other.value = -1;
    ++alive;
    ++moves;
  }
  Counted& operator=(Counted const&) = delete;
  Counted& operator=(Counted&&) = delete;
  ~Counted() { --alive; }

  friend bool operator==(Counted const& a, Counted const& b) {
    return a.value == b.value;
  }

  int value;
};
int Counted::alive{0};
int Counted::copies{0};
int Counted::moves{0};

using Mixed = variant<uint8_t, Counted>;

// Neither copied nor moved, so that only emplace() puts it into a variant;
// made of two arguments, and counted as Counted is.
struct Pinned {
  static int alive;

  Pinned(KeyPress press_in, Tick tick_in) : press{press_in}, tick{tick_in} {
    ++alive;
  }
  Pinned(Pinned const&) = delete;
  Pinned(Pinned&&) = delete;
  Pinned& operator=(Pinned const&) = delete;
  Pinned& operator=(Pinned&&) = delete;
  ~Pinned() { --alive; }

  KeyPress press;
  Tick tick;
};
int Pinned::alive{0};

// Moved, never copied, as a type that owns what it holds; of 1 byte, so that
// the size of a variant of it shows every byte; counted as Pinned is.
struct MovedOnly {
  static int alive;

  explicit MovedOnly(uint8_t key_in) : key{key_in} { ++alive; }
  MovedOnly(MovedOnly const&) = delete;
  MovedOnly(MovedOnly&& other) noexcept : key{other.key} { ++alive; }
  MovedOnly& operator=(MovedOnly const&) = delete;
  MovedOnly& operator=(MovedOnly&&) = delete;
  ~MovedOnly() { --alive; }

  uint8_t key;
};
int MovedOnly::alive{0};

// Copied, never moved, as a type may declare it; counted as Pinned is.
struct CopiedOnly {
  static int alive;

  explicit CopiedOnly(uint8_t key_in) : key{key_in} { ++alive; }
  CopiedOnly(CopiedOnly const& other) : key{other.key} { ++alive; }
  CopiedOnly(CopiedOnly&&) = delete;
  CopiedOnly& operator=(CopiedOnly const&) = delete;
  CopiedOnly& operator=(CopiedOnly&&) = delete;
  ~CopiedOnly() { --alive; }

  uint8_t key;
};
int CopiedOnly::alive{0};

// An index of 1 byte beside the largest alternative; trivially copyable when
// every alternative is, so that a spsc_queue takes it.
static_assert(sizeof(variant<uint8_t, uint16_t>) == 4);
static_assert(sizeof(Event) == 8);
static_assert(std::is_trivially_copyable_v<Event>);
static_assert(std::is_trivially_destructible_v<Event>);
static_assert(!std::is_trivially_copyable_v<Mixed>);
static_assert(!std::is_trivially_destructible_v<Mixed>);
// Trivially copyable only where each alternative is assignable as well, as
// the compiler's assignment would be deleted otherwise.
static_assert(std::is_trivially_copyable_v<Fixed>);
static_assert(!std::is_trivially_copyable_v<variant<Fixed, KeyPress>>);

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

// Made, asked and read when compiled.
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
static_assert(kTick.visit(Overload([](KeyPress const&) { return 0u; },
                                   [](Tick const& tick) { return tick.ms; })) ==
              5);

// No value, one byte, and every one equal to every other, when compiled too.
static_assert(sizeof(monostate) == 1);
static_assert(std::is_trivially_copyable_v<monostate>);
static_assert(monostate{} == monostate{});
static_assert(!(monostate{} != monostate{}));
static_assert(sizeof(variant<monostate, uint8_t>) == 2);

// Made of a value only where one alternative takes it as an overload would,
// and none narrows it: an int16_t makes the int32_t of a variant of a uint8_t
// and an int32_t, as it would narrow to the uint8_t; an int32_t makes neither
// of a uint8_t and a uint16_t; and a uint8_t neither message, as neither
// converts from it, though either can be made of it in braces.
static_assert(std::is_constructible_v<variant<uint8_t, int32_t>, int16_t>);
static_assert(!std::is_constructible_v<variant<uint8_t, uint16_t>, int32_t>);
static_assert(!std::is_constructible_v<Event, uint8_t>);
static_assert(!std::is_convertible_v<Event, KeyPress>);
// Nor of a pointer that only a bool would take, nor of a class, which C++20
// lets make a bool by its operator bool, or by a pointer it converts to.
// Implicit, as the conversion is what is tested (C-4).
struct Flag {
  // NOLINTNEXTLINE(google-explicit-constructor)
  operator bool() const { return true; }  // NOLINT(runtime/explicit)
};
struct ToText {
  // NOLINTNEXTLINE(google-explicit-constructor)
  operator char const*() const { return "text"; }  // NOLINT(runtime/explicit)
};
struct Member {
  int value;
};
static_assert(!std::is_constructible_v<variant<bool, uint8_t>, char const*>);
static_assert(!std::is_constructible_v<variant<bool, KeyPress>, Flag>);
static_assert(!std::is_constructible_v<variant<bool, KeyPress>, ToText>);
// The class goes to a number it converts to, as there it does not narrow.
static_assert(std::is_constructible_v<variant<bool, uint8_t>, Flag>);
static_assert(!std::is_constructible_v<variant<bool, uint8_t>, int Member::*>);
// Nor floating point, which narrows to bool since C++11, but not to avr-gcc
// 7.3, a bug of GCC fixed in GCC 10.
static_assert(!std::is_constructible_v<variant<bool, KeyPress>, float>);
// A bool, an integer or an enum it still takes, where it does not narrow.
enum class Level : uint8_t { kLow, kHigh };
static_assert(std::is_constructible_v<variant<bool, Level>, bool>);
static_assert(!std::is_constructible_v<variant<bool, Level>, int>);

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
static_assert(Measure{Length{3}} == Measure{Length{3}});
static_assert(Measure{Length{3}} != Measure{Length{4}});
static_assert(Measure{Weight{3}} != Measure{Length{3}});

class VariantTest : public ::testing::Test {
 protected:
  void SetUp() override {
    Counted::alive = 0;
    Counted::copies = 0;
    Counted::moves = 0;
    Pinned::alive = 0;
    MovedOnly::alive = 0;
    CopiedOnly::alive = 0;
  }
  // Each alternative made was destroyed.
  void TearDown() override {
    EXPECT_EQ(Counted::alive, 0);
    EXPECT_EQ(Pinned::alive, 0);
    EXPECT_EQ(MovedOnly::alive, 0);
    EXPECT_EQ(CopiedOnly::alive, 0);
  }
};

TEST_F(VariantTest, HoldsTheFirstAlternativeValueInitializedByDefault) {
  // Of an alternative that is not trivially copyable, so that the compiler
  // makes it when running, as a test of coverage counts it, and not before.
  Mixed const value;

  EXPECT_EQ(value.index(), 0u);
  ASSERT_NE(value.get_if<uint8_t>(), nullptr);
  EXPECT_EQ(*value.get_if<uint8_t>(), 0);
}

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

TEST_F(VariantTest, ChoosesTheAlternativeAsAnOverloadWould) {
  variant<uint8_t, uint32_t> const widened{uint16_t{300}};
  variant<int32_t, bool> const exact{true};

  EXPECT_TRUE(widened.holds_alternative<uint32_t>());
  EXPECT_EQ(*widened.get_if<uint32_t>(), 300u);
  EXPECT_TRUE(exact.holds_alternative<bool>());
}

void DoNothing() {}

// A pointer makes no bool, as in C++20: a text makes the string_view and a
// function the inplace_function, though either is a pointer that converts to
// a bool. SelfCheck shows it on avr-gcc 7.3, which alone would take the bool.
TEST_F(VariantTest, MakesNoBoolOfAPointer) {
  variant<bool, utl::string_view> const text{"text"};
  variant<bool, utl::inplace_function<void()>> const action{&DoNothing};
  variant<bool, uint8_t> const flag{true};

  EXPECT_TRUE(text.holds_alternative<utl::string_view>());
  EXPECT_TRUE(action.holds_alternative<utl::inplace_function<void()>>());
  EXPECT_TRUE(flag.holds_alternative<bool>());
}

// A class goes to the alternative it converts to, never to the bool.
TEST_F(VariantTest, GivesAClassTheAlternativeItConvertsTo) {
  variant<bool, uint8_t> const number{Flag{}};
  variant<bool, char const*> const text{ToText{}};

  EXPECT_TRUE(number.holds_alternative<uint8_t>());
  EXPECT_EQ(*number.get_if<uint8_t>(), 1);
  EXPECT_TRUE(text.holds_alternative<char const*>());
}

// A vector of GCC and clang: an odd type, of no class and no number, which
// the rule of a bool alternative must not stop the build at, beside a bool or
// not.
using Lanes = uint8_t __attribute__((vector_size(4)));

TEST_F(VariantTest, TakesAnOddTypeBesideABoolOrNot) {
  Lanes const lanes{1, 2, 3, 4};

  variant<Lanes, char const*> const alone{lanes};
  variant<bool, Lanes> const beside{lanes};

  EXPECT_EQ(alone.index(), 0u);
  EXPECT_EQ(beside.index(), 1u);
}

TEST_F(VariantTest, GivesTheAlternativeByTypeOrIndex) {
  Event press{KeyPress{3}};

  ASSERT_NE(press.get_if<KeyPress>(), nullptr);
  EXPECT_EQ(press.get_if<KeyPress>()->key, 3);
  EXPECT_EQ(press.get_if<0>(), press.get_if<KeyPress>());
  press.get_if<0>()->key = 4;
  EXPECT_EQ(press.get_if<KeyPress>()->key, 4);
}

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

TEST_F(VariantTest, GetReturnsACopyOfTheAlternative) {
  Event const tick{Tick{1000}};

  EXPECT_EQ(tick.get<Tick>().ValueOr(Tick{0}).ms, 1000u);
  EXPECT_EQ(tick.get<1>().ValueOr(Tick{0}).ms, 1000u);
  EXPECT_EQ(Event{KeyPress{7}}.get<KeyPress>().ValueOr(KeyPress{0}).key, 7);
}

TEST_F(VariantTest, GetReturnsWrongAlternativeForAnother) {
  Event const tick{Tick{1000}};

  EXPECT_EQ(tick.get<KeyPress>().status(), VariantError::kWrongAlternative);
  EXPECT_EQ(tick.get<0>().status(), VariantError::kWrongAlternative);
}

TEST_F(VariantTest, VisitCallsTheVisitorWithTheAlternative) {
  auto const describe{Overload([](KeyPress const& press) { return press.key; },
                               [](Tick const&) { return uint8_t{0xff}; })};
  Event const press{KeyPress{3}};
  Event const tick{Tick{1000}};

  EXPECT_EQ(press.visit(describe), 3);
  EXPECT_EQ(tick.visit(describe), 0xff);
}

TEST_F(VariantTest, VisitGivesAVisitorTheAlternativeToChange) {
  Event tick{Tick{1000}};

  tick.visit(Overload([](KeyPress& press) { press.key = 0; },
                      [](Tick& value) { value.ms += 5; }));

  EXPECT_EQ(tick.get_if<Tick>()->ms, 1005u);
}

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

TEST_F(VariantTest, VisitGivesTheAlternativeOfATemporaryAsAnRvalue) {
  auto const kind{Overload(
      [](KeyPress&&) { return 'r'; }, [](KeyPress const&) { return 'l'; },
      [](Tick&&) { return 'r'; }, [](Tick const&) { return 'l'; })};
  Event const named{Tick{1}};

  EXPECT_EQ(Event{Tick{1}}.visit(kind), 'r');
  EXPECT_EQ(Event{KeyPress{1}}.visit(kind), 'r');
  EXPECT_EQ(named.visit(kind), 'l');
}

TEST_F(VariantTest, VisitsAConstTemporaryWithAVisitorThatReturnsAValue) {
  Event const named{Tick{7}};

  uint32_t const ms{static_cast<Event const&&>(named).visit(
      Overload([](KeyPress const&) { return 0u; },
               [](Tick const& tick) { return tick.ms; }))};

  EXPECT_EQ(ms, 7u);
}

TEST_F(VariantTest, ComparesByAlternativeAndValue) {
  Event const press{KeyPress{3}};

  EXPECT_EQ(press, (Event{KeyPress{3}}));
  EXPECT_NE(press, (Event{KeyPress{4}}));
  EXPECT_NE(press, (Event{Tick{3}}));
  EXPECT_FALSE(press != (Event{KeyPress{3}}));
}

TEST_F(VariantTest, ComparesAlternativesWhoseEqualityGivesNoBool) {
  Measure const weight{Weight{250}};

  EXPECT_EQ(weight, (Measure{Weight{250}}));
  EXPECT_NE(weight, (Measure{Weight{300}}));
  EXPECT_NE(weight, (Measure{Length{250}}));
}

TEST_F(VariantTest, TakesAnotherAlternativeWhenAssigned) {
  Event event{KeyPress{3}};

  event = Tick{20};

  EXPECT_TRUE(event.holds_alternative<Tick>());
  EXPECT_EQ(event.get_if<Tick>()->ms, 20u);
}

// Destroyed and made anew, as is an alternative that is not trivially
// copyable, and so no longer trivially copyable itself.
TEST_F(VariantTest, AssignsAnAlternativeThatCannotBeAssigned) {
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
  static int copies;

  explicit Legacy(int value_in) : value{value_in} {}
  Legacy(Legacy const& other) : value{other.value} { ++copies; }

  int value;
};
int Legacy::copies{0};

TEST_F(VariantTest, HoldsAnAlternativeWithTheCompilersAssignment) {
  variant<Legacy, uint8_t> value{Legacy{5}};
  int const copies_before{Legacy::copies};
  variant<Legacy, uint8_t> const copy{value};

  value = uint8_t{1};

  EXPECT_EQ(Legacy::copies, copies_before + 1);
  EXPECT_EQ(copy.get_if<Legacy>()->value, 5);
  EXPECT_EQ(*value.get_if<uint8_t>(), 1);
}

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

TEST_F(VariantTest, CopiesAnAlternativeThatIsNotTriviallyCopyable) {
  Mixed original{Counted{5}};
  int const copies_before{Counted::copies};

  Mixed const copy{original};
  original = uint8_t{1};

  EXPECT_EQ(Counted::copies, copies_before + 1);
  EXPECT_EQ(Counted::alive, 1);
  EXPECT_EQ(copy.get_if<Counted>()->value, 5);
}

TEST_F(VariantTest, MovesAnAlternativeThatIsNotTriviallyCopyable) {
  Mixed original{Counted{5}};
  int const copies_before{Counted::copies};
  int const moves_before{Counted::moves};

  Mixed const moved{static_cast<Mixed&&>(original)};

  EXPECT_EQ(Counted::moves, moves_before + 1);
  EXPECT_EQ(Counted::copies, copies_before);
  EXPECT_EQ(moved.get_if<Counted>()->value, 5);
}

TEST_F(VariantTest, MovesAnAlternativeThatCannotBeCopied) {
  variant<uint8_t, MovedOnly> original{MovedOnly{5}};

  variant<uint8_t, MovedOnly> const moved{
      static_cast<variant<uint8_t, MovedOnly>&&>(original)};

  EXPECT_EQ(moved.get_if<MovedOnly>()->key, 5);
}

TEST_F(VariantTest, CopiesAnAlternativeThatCannotBeMovedWhenMoved) {
  CopiedOnly const five{5};
  variant<uint8_t, CopiedOnly> original{five};

  variant<uint8_t, CopiedOnly> const moved{
      static_cast<variant<uint8_t, CopiedOnly>&&>(original)};

  EXPECT_EQ(moved.get_if<CopiedOnly>()->key, 5);
}

TEST_F(VariantTest, DestroysTheAlternativeItHeldWhenAssigned) {
  Mixed value{Counted{5}};
  Mixed const number{uint8_t{2}};

  value = number;

  EXPECT_EQ(Counted::alive, 0);
  EXPECT_EQ(*value.get_if<uint8_t>(), 2);
}

TEST_F(VariantTest, CopiesTheAlternativeOfAnotherWhenAssigned) {
  Mixed value{uint8_t{2}};
  Mixed const counted{Counted{5}};
  int const copies_before{Counted::copies};

  value = counted;

  EXPECT_EQ(Counted::copies, copies_before + 1);
  EXPECT_EQ(Counted::alive, 2);
  EXPECT_EQ(value.get_if<Counted>()->value, 5);
}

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

TEST_F(VariantTest, CopiesTheAlternativeOfTheSameTypeWhenAssigned) {
  Mixed value{Counted{5}};
  Mixed const other{Counted{6}};
  int const copies_before{Counted::copies};

  value = other;

  EXPECT_EQ(Counted::copies, copies_before + 1);
  EXPECT_EQ(Counted::alive, 2);
  EXPECT_EQ(value.get_if<Counted>()->value, 6);
}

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

TEST_F(VariantTest, AssignsASingleAlternative) {
  variant<Counted> one{Counted{5}};

  one = variant<Counted>{Counted{6}};

  EXPECT_EQ(one.index(), 0u);
  EXPECT_EQ(one.get_if<Counted>()->value, 6);
  EXPECT_EQ(Counted::alive, 1);
}

TEST_F(VariantTest, VisitsASingleAlternative) {
  variant<Counted> const one{Counted{5}};

  int const seen{
      one.visit([](Counted const& counted) { return counted.value; })};

  EXPECT_EQ(seen, 5);
}

TEST_F(VariantTest, KeepsItsAlternativeWhenAssignedItself) {
  Mixed value{Counted{5}};
  Mixed& same{value};

  value = same;
  value = static_cast<Mixed&&>(same);

  EXPECT_EQ(value.get_if<Counted>()->value, 5);
  EXPECT_EQ(Counted::alive, 1);
}

TEST_F(VariantTest, VisitsAnAlternativeThatIsNotTriviallyCopyable) {
  Mixed const value{Counted{5}};

  int const seen{value.visit(
      Overload([](uint8_t number) { return 0 + number; },
               [](Counted const& counted) { return counted.value; }))};

  EXPECT_EQ(seen, 5);
}

TEST_F(VariantTest, EmplaceMakesTheAlternativeAtAnIndex) {
  Event event{KeyPress{3}};

  Tick const& tick{event.emplace<1>(Tick{20})};

  EXPECT_EQ(event.index(), 1u);
  EXPECT_EQ(&tick, event.get_if<1>());
  EXPECT_EQ(tick.ms, 20u);
}

TEST_F(VariantTest, EmplaceMakesTheAlternativeOfATypeFromItsArguments) {
  variant<uint8_t, Pinned> spot;

  Pinned const& pinned{spot.emplace<Pinned>(KeyPress{2}, Tick{3})};

  EXPECT_TRUE(spot.holds_alternative<Pinned>());
  EXPECT_EQ(&pinned, spot.get_if<Pinned>());
  EXPECT_EQ(pinned.press.key, 2);
  EXPECT_EQ(pinned.tick.ms, 3u);
}

TEST_F(VariantTest, EmplaceValueInitializesWithoutArguments) {
  Event event{Tick{20}};

  event.emplace<KeyPress>();

  EXPECT_EQ(event.get_if<KeyPress>()->key, 0);
}

TEST_F(VariantTest, EmplaceDestroysTheAlternativeItHeld) {
  Mixed value{Counted{5}};

  value.emplace<uint8_t>(uint8_t{7});

  EXPECT_EQ(Counted::alive, 0);
  EXPECT_EQ(*value.get_if<uint8_t>(), 7);
}

TEST_F(VariantTest, EmplaceReplacesAnAlternativeOfTheSameType) {
  Mixed value{Counted{5}};

  value.emplace<Counted>(6);

  EXPECT_EQ(Counted::alive, 1);
  EXPECT_EQ(value.get_if<Counted>()->value, 6);
}

TEST(MonostateTest, EqualsEveryOther) {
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

TEST_F(VariantTest, ComparesTwoThatHoldAMonostateEqual) {
  variant<monostate, KeyPress> const none;
  variant<monostate, KeyPress> const press{KeyPress{3}};

  EXPECT_EQ(none, (variant<monostate, KeyPress>{}));
  EXPECT_NE(none, press);
}

TEST_F(VariantTest, VisitsAMonostate) {
  variant<monostate, KeyPress> const none;

  uint8_t const seen{
      none.visit(Overload([](monostate) { return uint8_t{0xff}; },
                          [](KeyPress const& press) { return press.key; }))};

  EXPECT_EQ(seen, 0xff);
}

}  // namespace
}  // namespace utl_test
