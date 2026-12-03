// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*!
 * \file
 * \brief One value of several types: std::variant, from C++17, for gnu++11.
 *
 * What would throw returns a Result instead.
 */

#ifndef UTL_SRC_UTL_VARIANT_H_
#define UTL_SRC_UTL_VARIANT_H_

#include <stddef.h>
#include <stdint.h>

#include "utl/internal/in_place.h"
#include "utl/internal/type_traits.h"
#include "utl/result.h"
#include "utl/variant_error.h"

namespace utl {

/*! \cond */
// What a sketch does not see: how the alternatives are kept, chosen and
// reached.
namespace internal {

// The index of an alternative as a type: which one to make.
template <size_t Index>
struct InPlaceIndex {};

// kValue is how often Wanted is among Types.
template <typename Wanted, typename... Types>
struct CountOf {
  static constexpr size_t kValue{0};
};
template <typename Wanted, typename First, typename... Rest>
struct CountOf<Wanted, First, Rest...> {
  static constexpr size_t kValue{(IsSame<Wanted, First>::kValue ? 1u : 0u) +
                                 CountOf<Wanted, Rest...>::kValue};
};

// kValue is the index of Wanted among Types. The first is reached only once
// none is left, so that a type that is none of them stops the build with its
// own message rather than with one about a template no specialization fits.
template <typename Wanted, typename... Types>
struct IndexOf {
  static_assert(sizeof...(Types) > 0,
                "variant: the type is none of its alternatives");
  static constexpr size_t kValue{0};
};
template <typename Wanted, typename... Rest>
struct IndexOf<Wanted, Wanted, Rest...> {
  static constexpr size_t kValue{0};
};
template <typename Wanted, typename First, typename... Rest>
struct IndexOf<Wanted, First, Rest...> {
  static constexpr size_t kValue{1 + IndexOf<Wanted, Rest...>::kValue};
};

// The type at Index of Types; beyond them, as IndexOf, a message of its own.
template <size_t Index, typename... Types>
struct TypeAtImpl {
  static_assert(sizeof...(Types) > 0,
                "variant: the index is beyond its alternatives");
  using Type = void;
};
template <typename First, typename... Rest>
struct TypeAtImpl<0, First, Rest...> {
  using Type = First;
};
template <size_t Index, typename First, typename... Rest>
struct TypeAtImpl<Index, First, Rest...> {
  using Type = typename TypeAtImpl<Index - 1, Rest...>::Type;
};

/*
 * Room for one of Types, none of them made by the default constructor: a
 * union of the first and a union of the rest, as a union cannot take a pack.
 * A constexpr constructor makes the alternative at Index, so that a variant of
 * trivial types is made when compiled. Alternatives that are not all
 * trivially copyable and assignable need a destructor of the union, which then
 * does nothing:
 * the variant destroys what it made. The end of the list is a byte, made by
 * the default constructor, so that a union made empty has a member made.
 *
 * An alternative is kept without its const, so that it is made and
 * destroyed in place like any other; the variant gives it out as declared,
 * const, through get_if(), emplace() and visit().
 */
template <bool Trivial, typename... Types>
union VariantStorage {
  constexpr VariantStorage() : none{} {}

  uint8_t none;
};
template <typename First, typename... Rest>
union VariantStorage<true, First, Rest...> {
  constexpr VariantStorage() : rest{} {}
  // Parentheses, not braces, as the standard forwards arguments to a
  // constructor: braces would choose a constructor of First that takes an
  // initializer_list, which a copy or a move does not mean.
  template <typename... Args>
  constexpr explicit VariantStorage(InPlaceIndex<0> /*index*/, Args&&... args)
      // NOLINTNEXTLINE(house-braced-member-init): T-3, forwarded, see above
      : first(static_cast<Args&&>(args)...) {}
  template <size_t Index, typename... Args>
  constexpr explicit VariantStorage(InPlaceIndex<Index> /*index*/,
                                    Args&&... args)
      : rest{InPlaceIndex<Index - 1>{}, static_cast<Args&&>(args)...} {}

  RemoveCv<First> first;
  VariantStorage<true, Rest...> rest;
};
template <typename First, typename... Rest>
union VariantStorage<false, First, Rest...> {
  constexpr VariantStorage() : rest{} {}
  template <typename... Args>
  constexpr explicit VariantStorage(InPlaceIndex<0> /*index*/, Args&&... args)
      // NOLINTNEXTLINE(house-braced-member-init): T-3, forwarded, as above
      : first(static_cast<Args&&>(args)...) {}
  template <size_t Index, typename... Args>
  constexpr explicit VariantStorage(InPlaceIndex<Index> /*index*/,
                                    Args&&... args)
      : rest{InPlaceIndex<Index - 1>{}, static_cast<Args&&>(args)...} {}
  // NOLINTNEXTLINE(modernize-use-equals-default): = default would be deleted.
  ~VariantStorage() {}
  // Deleted, as the variant copies and moves the one it holds itself; by an
  // alternative that is not trivially copyable, already.
  VariantStorage(VariantStorage const&) = delete;
  VariantStorage& operator=(VariantStorage const&) = delete;

  RemoveCv<First> first;
  VariantStorage<false, Rest...> rest;
};

// The alternative at Index of a storage, const or not, through the unions of
// the rest.
template <size_t Index>
struct AlternativeAt {
  template <typename Storage>
  static constexpr auto Of(Storage& storage)
      -> decltype(AlternativeAt<Index - 1>::Of(storage.rest)) {
    return AlternativeAt<Index - 1>::Of(storage.rest);
  }
};
template <>
struct AlternativeAt<0> {
  // decltype((x)) is a reference, const where the storage is; decltype(x)
  // would be the declared type alone. The check takes the one for the other.
  template <typename Storage>
  // NOLINTNEXTLINE(readability-redundant-parentheses): S-5, see above
  static constexpr auto Of(Storage& storage) -> decltype((storage.first)) {
    return storage.first;
  }
};

/*
 * Calls Operation::At<index>(args...), for an index known only at run time:
 * one comparison per alternative, from the first, which the compiler inlines
 * into a chain or a jump. Not a table of function pointers, whose calls
 * neither inline nor can be followed by the analysis of the stack (make
 * stack). The last alternative is taken without a comparison, as the index
 * is always one of them.
 */
template <size_t Index, size_t Last>
struct Dispatch {
  template <typename Operation, typename... Args>
  static constexpr auto Call(uint8_t index, Args&&... args)
      -> decltype(Operation::template At<Index>(static_cast<Args&&>(args)...)) {
    return (index == Index)
               ? Operation::template At<Index>(static_cast<Args&&>(args)...)
               : Dispatch<Index + 1, Last>::template Call<Operation>(
                     index, static_cast<Args&&>(args)...);
  }
};
template <size_t Last>
struct Dispatch<Last, Last> {
  template <typename Operation, typename... Args>
  static constexpr auto Call(uint8_t /*index*/, Args&&... args)
      -> decltype(Operation::template At<Last>(static_cast<Args&&>(args)...)) {
    return Operation::template At<Last>(static_cast<Args&&>(args)...);
  }
};

// What Dispatch does with the alternative at Index.

// Makes a copy of the alternative of `from` in `to`, where none is made. In
// parentheses here and below, as the standard makes an object of an object
// (T-3): braces would choose a constructor of an initializer_list.
struct CopyAlternative {
  template <size_t Index, typename Storage>
  static void At(Storage& to, Storage const& from) {
    using Alternative = RemoveReference<decltype(AlternativeAt<Index>::Of(to))>;
    ::new (InPlace{__builtin_addressof(AlternativeAt<Index>::Of(to))})
        Alternative(AlternativeAt<Index>::Of(from));
  }
};

// Moves the alternative of `from` into `to`, where none is made.
struct MoveAlternative {
  template <size_t Index, typename Storage>
  static void At(Storage& to, Storage& from) {
    using Alternative = RemoveReference<decltype(AlternativeAt<Index>::Of(to))>;
    ::new (InPlace{__builtin_addressof(AlternativeAt<Index>::Of(to))})
        Alternative(static_cast<Alternative&&>(AlternativeAt<Index>::Of(from)));
  }
};

struct DestroyAlternative {
  template <size_t Index, typename Storage>
  static void At(Storage& storage) {
    using Alternative =
        RemoveReference<decltype(AlternativeAt<Index>::Of(storage))>;
    AlternativeAt<Index>::Of(storage).~Alternative();
  }
};

struct EqualAlternatives {
  template <size_t Index, typename Storage>
  static constexpr bool At(Storage const& a, Storage const& b) {
    return AlternativeAt<Index>::Of(a) == AlternativeAt<Index>::Of(b);
  }
};

// Declared, const where Kept is.
template <typename Kept, typename Declared>
struct WithConstOf {
  using Type = Declared;
};
template <typename Kept, typename Declared>
struct WithConstOf<Kept const, Declared> {
  using Type = Declared const;
};

/*
 * The alternative at Index of a storage, kept without its const, as Types
 * declare it, and const where the storage is: a visitor must not write a
 * const alternative. It returns the member of the storage, never a parameter
 * of its own, whose reference a temporary would outlive.
 */
template <typename... Types>
struct DeclaredAt {
  template <size_t Index, typename Storage>
  using Type =
      typename WithConstOf<Storage,
                           typename TypeAtImpl<Index, Types...>::Type>::Type;

  template <size_t Index, typename Storage>
  static constexpr Type<Index, Storage>& Of(Storage& storage) {
    return AlternativeAt<Index>::Of(storage);
  }
};

// Calls the visitor with the alternative as Types declare it.
template <typename... Types>
struct VisitAlternative {
  template <size_t Index, typename Visitor, typename Storage>
  static constexpr auto At(Visitor& visitor, Storage& storage)
      -> decltype(visitor(DeclaredAt<Types...>::template Of<Index>(storage))) {
    return visitor(DeclaredAt<Types...>::template Of<Index>(storage));
  }
};

// As VisitAlternative, the alternative of a temporary variant moved out.
template <typename... Types>
struct VisitMovedAlternative {
  template <size_t Index, typename Visitor, typename Storage>
  static constexpr auto At(Visitor& visitor, Storage& storage)
      -> decltype(visitor(
          Move(DeclaredAt<Types...>::template Of<Index>(storage)))) {
    return visitor(Move(DeclaredAt<Types...>::template Of<Index>(storage)));
  }
};

/*
 * The storage and the index of the alternative it holds. For alternatives
 * that are all trivially copyable and assignable, copying, moving and
 * destroying are those of the compiler, and a variant of them is trivially
 * copyable itself, as a spsc_queue asks of its elements: its bytes are
 * copied, those of the alternatives it does not hold among them.
 */
template <bool Trivial, typename... Types>
struct VariantBase {
  template <size_t Index, typename... Args>
  constexpr explicit VariantBase(InPlaceIndex<Index> index, Args&&... args)
      : storage{index, static_cast<Args&&>(args)...},
        active{static_cast<uint8_t>(Index)} {}

  // Nothing to destroy: a trivially copyable alternative is trivially
  // destructible as well.
  void Destroy() {}

  VariantStorage<true, Types...> storage;
  uint8_t active;
};

// For alternatives that are not: the one it holds is copied, moved and
// destroyed itself, and assigned by destroying it and making the other's, so
// that an alternative that cannot be assigned, as one with a const member,
// can still be held. A struct, all public, as a variant holds it privately
// and a sketch sees nothing of it. Whether it may be copied and moved at all,
// VariantBase decides below.
template <typename... Types>
struct VariantOwner {
  using OnActive = Dispatch<0, sizeof...(Types) - 1>;

  VariantOwner() = delete;
  template <size_t Index, typename... Args>
  constexpr explicit VariantOwner(InPlaceIndex<Index> index, Args&&... args)
      : storage{index, static_cast<Args&&>(args)...},
        active{static_cast<uint8_t>(Index)} {}

  VariantOwner(VariantOwner const& other) : storage{}, active{other.active} {
    OnActive::template Call<CopyAlternative>(active, storage, other.storage);
  }

  VariantOwner(VariantOwner&& other) noexcept
      : storage{}, active{other.active} {
    OnActive::template Call<MoveAlternative>(active, storage, other.storage);
  }

  VariantOwner& operator=(VariantOwner const& other) & {
    if (this != &other) {
      Destroy();
      active = other.active;
      OnActive::template Call<CopyAlternative>(active, storage, other.storage);
    }
    return *this;
  }

  VariantOwner& operator=(VariantOwner&& other) & noexcept {
    if (this != &other) {
      Destroy();
      active = other.active;
      OnActive::template Call<MoveAlternative>(active, storage, other.storage);
    }
    return *this;
  }

  ~VariantOwner() { Destroy(); }

  void Destroy() {
    OnActive::template Call<DestroyAlternative>(active, storage);
  }

  VariantStorage<false, Types...> storage;
  uint8_t active;
};

// kValue is whether an Alternative is made of an Arg, as CopyAlternative and
// MoveAlternative make it: in place, in parentheses.
template <typename Alternative, typename Arg, typename = void>
struct IsMadeOf {
  static constexpr bool kValue{false};
};
template <typename Alternative, typename Arg>
struct IsMadeOf<
    Alternative, Arg,
    Void<decltype(::new (DeclVal<InPlace>()) Alternative(DeclVal<Arg>()))>> {
  static constexpr bool kValue{true};
};

/*
 * Bases that delete the copying, or the moving, of the class that derives
 * from them, where Allowed is false: the compiler's own of that class is
 * deleted then, so that a trait, as std::is_copy_constructible, says so,
 * rather than a copy written by hand that only fails once it is made. Each
 * keeps the other: a deleted copy keeps the move, and a deleted move, which
 * the compiler's of the derived class then leaves out of the overloads, lets
 * a move copy.
 */
template <bool Allowed>
struct CopyGate {};
template <>
struct CopyGate<false> {
  CopyGate() = default;
  CopyGate(CopyGate const&) = delete;
  CopyGate(CopyGate&&) noexcept = default;
  CopyGate& operator=(CopyGate const&) = delete;
  CopyGate& operator=(CopyGate&&) noexcept = default;
  ~CopyGate() = default;
};
template <bool Allowed>
struct MoveGate {};
template <>
struct MoveGate<false> {
  MoveGate() = default;
  MoveGate(MoveGate const&) = default;
  MoveGate(MoveGate&&) = delete;
  MoveGate& operator=(MoveGate const&) = default;
  MoveGate& operator=(MoveGate&&) = delete;
  ~MoveGate() = default;
};

// The owner, copied only where each alternative is, and moved where each
// is, or else copied; an alternative is copied from a const one and moved
// from one that is not, both kept without their const. Derived from the
// owner rather than holding it (C-8), as only the compiler's copying of a
// class with the gates among its bases is deleted with them, and a gate held
// as a member would take a byte.
template <typename... Types>
struct VariantBase<false, Types...>
    : VariantOwner<Types...>,
      CopyGate<AllOf<IsMadeOf<RemoveCv<Types>,
                              RemoveCv<Types> const&>::kValue...>::kValue>,
      MoveGate<AllOf<
          IsMadeOf<RemoveCv<Types>, RemoveCv<Types>&&>::kValue...>::kValue> {
  using VariantOwner<Types...>::VariantOwner;
};

/*
 * The index of the alternative a value of Arg makes, chosen as C++20 chooses
 * it: as among overloads F(T) for each of Types, leaving out each T that Arg
 * would narrow to in braces. Each derives from the chooser of the rest, as
 * overloads are gathered from bases only. None that fits, or two that fit
 * alike, leave ChosenIndex without a type, and so a variant without the
 * constructor.
 *
 * Whether a T is left out is decided by the class, a ChooserStep of true or
 * false, and each F(T) is a plain function: a member template that leaves
 * itself out, brought in by `using` from a base, crashed clang 21 where no T
 * fit.
 */
template <typename Arg, size_t Index, typename... Types>
struct Chooser {
  // The end of the list: takes no value, so it is never chosen.
  static void Choose();
};

// kValue is whether an Alternative is made of an Arg in braces, which refuse
// narrowing.
template <typename Alternative, typename Arg, typename = void>
struct IsBracedFrom {
  static constexpr bool kValue{false};
};
template <typename Alternative, typename Arg>
struct IsBracedFrom<Alternative, Arg, BracedFrom<Alternative, Arg>> {
  static constexpr bool kValue{true};
};

// kValue is whether Bare is a class, a union or an enum.
template <typename Bare>
struct IsClassUnionOrEnum {
  static constexpr bool kValue{__is_class(Bare) || __is_union(Bare) ||
                               __is_enum(Bare)};
};

// kValue is whether Bare is a pointer or becomes one: a pointer to an object,
// a function or a member, nullptr, an array or a function.
template <typename Bare>
struct IsPointerLike {
  static constexpr bool kValue{
      IsPointer<Bare>::kValue || IsMemberPointer<Bare>::kValue ||
      IsSame<Bare, decltype(nullptr)>::kValue || IsArray<Bare>::kValue ||
      IsFunction<Bare>::kValue};
};

// kValue is whether Bare is an integer, as IsInteger tells it from floating
// point; asked of what is neither IsClassUnionOrEnum nor IsPointerLike, which
// of the standard types leaves the arithmetic ones.
template <typename Bare, bool = !IsClassUnionOrEnum<Bare>::kValue &&
                                !IsPointerLike<Bare>::kValue>
struct IsIntegerSource {
  static constexpr bool kValue{false};
};
template <typename Bare>
struct IsIntegerSource<Bare, true> {
  static constexpr bool kValue{IsInteger<Bare>::kValue};
};

// kValue is whether a bool alternative takes an Arg: a bool, an integer or an
// enum, never a class, a pointer, an array, a function or floating point.
// C++20 lets each of them make a bool as long as the conversion does not
// narrow. A pointer to bool narrows only since P1957, which GCC 10 and clang
// apply in every mode and avr-gcc 7.3 not at all; a floating point to bool
// narrows since C++11, which avr-gcc 7.3 does not see, a bug of GCC fixed in
// GCC 10; and a class converts to a bool through a pointer of its own, as
// Arduino's String does. Leaving them all out makes the choice the same on
// every target.
template <typename Arg>
struct IsBoolSource {
  using Bare = RemoveCvRef<Arg>;
  static constexpr bool kValue{IsSame<Bare, bool>::kValue || __is_enum(Bare) ||
                               IsIntegerSource<Bare>::kValue};
};

// kValue is whether an Arg that braces take may make the alternative, as
// IsBoolSource says where Asked, true otherwise. Asked only of a bool that
// braces take the Arg for, so that a type braces do not take for a bool, as a
// vector of GCC and clang, never meets IsBoolSource. A type they do take that
// is no number but an extension of a compiler, as clang's _Atomic(bool), may
// still stop the build there; no standard type does.
template <bool Asked, typename Arg>
struct TakesAsBool {
  static constexpr bool kValue{true};
};
template <typename Arg>
struct TakesAsBool<true, Arg> {
  static constexpr bool kValue{IsBoolSource<Arg>::kValue};
};

// kValue is whether an Alternative takes an Arg: in braces, which refuse
// narrowing, and as IsBoolSource says for a bool.
template <typename Alternative, typename Arg>
struct Takes {
  static constexpr bool kBraced{IsBracedFrom<Alternative, Arg>::kValue};
  static constexpr bool kBool{IsSame<RemoveCv<Alternative>, bool>::kValue};
  static constexpr bool kAsked{kBraced && kBool};
  static constexpr bool kValue{kBraced && TakesAsBool<kAsked, Arg>::kValue};
};

// An F(First) beside those of the rest, where Arg does not narrow to First.
template <bool Taken, typename Arg, size_t Index, typename First,
          typename... Rest>
struct ChooserStep : Chooser<Arg, Index + 1, Rest...> {
  using Chooser<Arg, Index + 1, Rest...>::Choose;
  static InPlaceIndex<Index> Choose(First);
};
// Only those of the rest, where it does.
template <typename Arg, size_t Index, typename First, typename... Rest>
struct ChooserStep<false, Arg, Index, First, Rest...>
    : Chooser<Arg, Index + 1, Rest...> {};

template <typename Arg, size_t Index, typename First, typename... Rest>
struct Chooser<Arg, Index, First, Rest...>
    : ChooserStep<Takes<First, Arg>::kValue, Arg, Index, First, Rest...> {};
template <typename Arg, typename... Types>
using ChosenIndex = decltype(Chooser<Arg, 0, Types...>::Choose(DeclVal<Arg>()));

// kValue is whether an Alternative can be assigned a copy of another: the
// compiler's assignment of a union of it is deleted otherwise.
template <typename Alternative, typename = void>
struct IsCopyAssignable {
  static constexpr bool kValue{false};
};
template <typename Alternative>
struct IsCopyAssignable<
    Alternative,
    Void<decltype(DeclVal<Alternative&>() = DeclVal<Alternative const&>())>> {
  static constexpr bool kValue{true};
};

// kValue is whether the compiler copies, moves and assigns an Alternative
// for the variant: it is trivially copyable, and can be assigned. Assigning
// is asked only of a type that is trivially copyable: naming the compiler's
// assignment of one with a copy constructor of its own warns in GCC
// (-Wdeprecated-copy), and such a type is no trivial one anyway.
template <typename Alternative, bool = __is_trivially_copyable(Alternative)>
struct IsTrivialAlternative {
  static constexpr bool kValue{false};
};
template <typename Alternative>
struct IsTrivialAlternative<Alternative, true> {
  static constexpr bool kValue{IsCopyAssignable<Alternative>::kValue};
};

// kValue is whether a variant of Types takes the base of the compiler's
// copying, moving and assigning.
template <typename... Types>
struct IsTrivialVariant {
  static constexpr bool kValue{
      AllOf<IsTrivialAlternative<RemoveCv<Types>>::kValue...>::kValue};
};

// What a call of a Visitor& with an Arg returns, and whether it can be made:
// void and false if not, so that visit() says so in its own words.
template <typename Visitor, typename Arg, typename = void>
struct CallResult {
  static constexpr bool kCallable{false};
  using Type = void;
};
template <typename Visitor, typename Arg>
struct CallResult<Visitor, Arg,
                  Void<decltype(DeclVal<Visitor&>()(DeclVal<Arg>()))>> {
  static constexpr bool kCallable{true};
  using Type = decltype(DeclVal<Visitor&>()(DeclVal<Arg>()));
};

// What a Visitor& returns for the first of the alternatives, as visit()
// passes them: the type each overload of visit() returns. Without a check of
// its own, as the compiler forms it for every overload it weighs.
// Through a struct, as an alias template takes no pack for a parameter that
// is none (CWG 1430).
template <typename Visitor, typename First, typename... Rest>
struct VisitResultImpl {
  using Type = typename CallResult<Visitor, First>::Type;
};
template <typename Visitor, typename... Args>
using VisitResult = typename VisitResultImpl<Visitor, Args...>::Type;

// Stops the build where a Visitor& does not take each of Args, or returns
// another type for one; kValue, true, is what visit() names to have it
// checked, in the body of the overload it calls alone.
template <typename Visitor, typename First, typename... Rest>
struct VisitsEach {
  static_assert(AllOf<CallResult<Visitor, First>::kCallable,
                      CallResult<Visitor, Rest>::kCallable...>::kValue,
                "variant: visit's visitor takes each alternative");
  static_assert(AllOf<IsSame<typename CallResult<Visitor, Rest>::Type,
                             VisitResult<Visitor, First>>::kValue...>::kValue,
                "variant: visit's visitor returns one type for every "
                "alternative");
  static constexpr bool kValue{true};
};

}  // namespace internal
/*! \endcond */

/*!
 * \brief An alternative that holds nothing, as std::monostate.
 *
 * First among the types of a variant, it makes one that may hold none of the
 * others, empty when made without a value, and one whose first type has no
 * default constructor:
 *
 * \code{.cpp}
 * utl::variant<utl::monostate, KeyPress, Tick> pending;  // no event yet
 * if (pending.holds_alternative<utl::monostate>()) { ... }
 * \endcode
 *
 * 1 byte, as any empty type, which the largest alternative takes in anyway.
 * Every one equals every other.
 *
 * \stddiff No `<` and its like, as variant has none either.
 */
struct monostate {
  /*!
   * \brief Returns true: every monostate equals every other.
   */
  friend constexpr bool operator==(monostate, monostate) { return true; }

  /*!
   * \brief Returns false: no monostate differs from another.
   *
   * \param[in] a A monostate.
   * \param[in] b Another monostate.
   */
  friend constexpr bool operator!=(monostate a, monostate b) {
    return !(a == b);
  }
};

/*!
 * \brief One value of one of `Types`, its alternatives.
 *
 * Above all a message that is one of several, handed from an interrupt to
 * `loop()`, and dealt with by its type:
 *
 * \code{.cpp}
 * struct KeyPress { uint8_t key; };
 * struct Tick { uint32_t ms; };
 * using Event = utl::variant<KeyPress, Tick>;
 *
 * utl::spsc_queue<Event, 8> events;
 * ISR(PCINT0_vect) { events.push(KeyPress{ReadKey()}); }
 *
 * void loop() {
 *   while (utl::optional<Event> const event{events.pop()}) {
 *     event->visit(utl::Overload(
 *         [](KeyPress const& press) { Enter(press.key); },
 *         [](Tick const& tick) { Blink(tick.ms); }));
 *   }
 * }
 *
 * Event const last{Tick{1000}};
 * if (KeyPress const* press{last.get_if<KeyPress>()}) { Enter(press->key); }
 * last.get<Tick>().ValueOr(Tick{0});  // a Result, as of an optional
 * \endcode
 *
 * It always holds one alternative: the first, value-initialized, when made
 * without a value. A value makes the alternative that an overload for each
 * of `Types` would take it as, leaving out each it would narrow to, as in
 * C++20: `Event{KeyPress{3}}` holds the KeyPress, and
 * `utl::variant<uint8_t, uint16_t>{int32_t{300}}` does not compile, as the
 * `int32_t` would narrow to either. A `bool` alternative takes only a `bool`,
 * an integer or an enum, never a class, a pointer, an array, a function or
 * floating point, so that the choice is the same on every target. Assigning a
 * value makes its alternative in place of the one held.
 *
 * \note A number written as it is, as `5`, is an `int`, whose width is the
 *       target's: `utl::variant<int16_t, int32_t>{5}` holds the `int16_t` on
 *       the Uno, where an `int` has 16 bits, and the `int32_t` on the host.
 *       Name the type, `int32_t{5}`, for one alternative on every target.
 *
 * It is the largest alternative and an index of 1 byte: an Event is 5 bytes
 * on the Uno. If every alternative is trivially copyable and can be assigned,
 * the variant is trivially copyable, as a spsc_queue asks of its elements, and
 * one made of a constant value is a constant when compiled. Otherwise copying
 * it copies the alternative it holds, moving moves it, and assigning one
 * destroys the alternative held and makes that of the other, so that an
 * alternative that cannot be assigned, as one with a `const` member, is held
 * as well. It is copied and copy-assigned only where each alternative can be
 * copied, and moved and move-assigned where each can be moved, or else, by a
 * copy, where each can be copied, as `std::is_copy_constructible` and its
 * like say.
 *
 * \tparam Types The types of the alternatives, 1 to 255 of them, each once; no
 *               reference, array, function, `void` or `volatile`, checked when
 *               compiled: the index is no `volatile`, and copying and comparing
 *               read an alternative as any other. A variant shared with an
 *               interrupt is read and written in a critical section (H-6,
 *               AVR-2), as any data wider than a byte is. 255 compile slowly,
 *               avr-gcc 7.3 takes most of a minute for one file. The first
 *               needs a default constructor for a variant made without a value.
 *               get() needs one of the type it returns, as its Result holds a
 *               value even with an error; for a type without one, use get_if().
 *
 * \stddiff holds_alternative(), get_if(), get() and visit() are members, where
 *          the standard has functions beside the class, which would have to be
 *          its friends (CodingStyle C-12); visit() is a member from C++26 as
 *          well. get() returns a copy in a Result, with
 *          VariantError::kWrongAlternative, where `std::get` throws
 *          `bad_variant_access`, as `optional::value()` does. A `bool`
 *          alternative takes no class, where C++20 takes one that converts to a
 *          `bool` without narrowing: avr-gcc 7.3 lets a class through that
 *          converts by a pointer, as Arduino's String does, and the host
 *          compilers do not; convert it first, `bool{flag}`. A `const`
 *          alternative is given out as declared, but a variant of one can be
 *          assigned, which replaces it, where `std::variant` cannot be. Each
 *          type once, as an alternative is named by its type. Never valueless,
 *          as no constructor throws: no `valueless_by_exception()` and no
 *          `variant_npos`. Assigning a variant of the same alternative destroys
 *          and makes it, where the standard assigns it. Left out are the
 *          constructors of `in_place_type` and `in_place_index`, swap(), `<`
 *          and its like, `variant_size`, `variant_alternative` and a visit of
 *          several variants.
 */
template <typename... Types>
class variant {
  static_assert(sizeof...(Types) > 0, "variant: at least one alternative");
  static_assert(
      internal::AllOf<
          (internal::IsSame<internal::RemoveReference<Types>, Types>::kValue &&
           !internal::IsArray<Types>::kValue &&
           !internal::IsFunction<Types>::kValue &&
           !internal::IsVoid<Types>::kValue &&
           !internal::IsVolatile<Types>::kValue)...>::kValue,
      "variant: no reference, array, function, void or volatile among its "
      "types");
  static_assert(static_cast<uint8_t>(sizeof...(Types)) == sizeof...(Types),
                "variant: at most 255 alternatives, as its index is a byte");
  static_assert(
      internal::AllOf<(internal::CountOf<Types, Types...>::kValue ==
                       1)...>::kValue,
      "variant: each type once, as an alternative is named by its type");

  template <size_t Index>
  using TypeAt = typename internal::TypeAtImpl<Index, Types...>::Type;
  template <typename Alternative>
  using IndexOf = internal::IndexOf<Alternative, Types...>;
  using OnActive = internal::Dispatch<0, sizeof...(Types) - 1>;

 public:
  /*! \brief Makes the first alternative, value-initialized. */
  constexpr variant() : state_{internal::InPlaceIndex<0>{}} {}

  /*!
   * \brief Makes the alternative that takes `value`, as an overload for each of
   *        `Types` would.
   *
   * Implicit, as in the standard, so that a function returns one alternative
   * as it is, and `event = Tick{0}` assigns one. Only where exactly one
   * alternative takes it best, and none that `value` would narrow to.
   *
   * \param[in] value What to make the alternative of, copied or moved.
   */
  template <typename Value,
            typename = internal::EnableIf<!internal::IsSame<
                internal::RemoveCvRef<Value>, variant>::kValue>,
            typename Chosen = internal::ChosenIndex<Value, Types...>>
  // NOLINTNEXTLINE(bugprone-forwarding-reference-overload)
  constexpr variant(Value&& value)  // NOLINT(runtime/explicit)
      : state_{Chosen{}, static_cast<Value&&>(value)} {
    // The EnableIf leaves a variant to the copy and move constructors;
    // clang-tidy sees only std::enable_if, which avr-gcc lacks.
  }

  /*! \brief Returns the index of the alternative it holds, from 0. */
  constexpr size_t index() const { return state_.active; }

  /*!
   * \brief Returns whether it holds the alternative of type `Alternative`.
   *
   * \tparam Alternative One of `Types`; any other stops the build.
   */
  template <typename Alternative>
  constexpr bool holds_alternative() const {
    return state_.active == IndexOf<Alternative>::kValue;
  }

  /*!
   * \brief Returns the alternative at `Index`, or null if it holds another.
   *
   * \tparam Index Its index among `Types`, from 0; one beyond them stops the
   *               build.
   * \return A pointer to the alternative, to read or write it, or null.
   */
  template <size_t Index>
  TypeAt<Index>* get_if() & {
    return (state_.active == Index)
               ? __builtin_addressof(
                     internal::AlternativeAt<Index>::Of(state_.storage))
               : nullptr;
  }

  /*!
   * \brief Returns the alternative at `Index`, or null if it holds another.
   *
   * \tparam Index Its index among `Types`, from 0; one beyond them stops the
   *               build.
   * \return A pointer to the alternative, to read it, or null.
   */
  template <size_t Index>
  constexpr TypeAt<Index> const* get_if() const& {
    return (state_.active == Index)
               ? __builtin_addressof(
                     internal::AlternativeAt<Index>::Of(state_.storage))
               : nullptr;
  }

  /*! \brief Deleted: of a temporary variant, the pointer would dangle. */
  template <size_t Index>
  TypeAt<Index> const* get_if() const&& = delete;

  /*!
   * \brief Returns the alternative of type `Alternative`, or null if it holds
   *        another.
   *
   * \tparam Alternative One of `Types`; any other stops the build.
   * \return A pointer to the alternative, to read or write it, or null.
   */
  template <typename Alternative>
  Alternative* get_if() & {
    return get_if<IndexOf<Alternative>::kValue>();
  }

  /*!
   * \brief Returns the alternative of type `Alternative`, or null if it holds
   *        another.
   *
   * \tparam Alternative One of `Types`; any other stops the build.
   * \return A pointer to the alternative, to read it, or null.
   */
  template <typename Alternative>
  constexpr Alternative const* get_if() const& {
    return get_if<IndexOf<Alternative>::kValue>();
  }

  /*! \brief Deleted: of a temporary variant, the pointer would dangle. */
  template <typename Alternative>
  Alternative const* get_if() const&& = delete;

  /*!
   * \brief Returns a copy of the alternative at `Index`, or
   *        VariantError::kWrongAlternative.
   *
   * A copy, as a Result holds a value, so that it holds of a temporary
   * variant too. To write, use get_if().
   *
   * \tparam Index Its index among `Types`, from 0; one beyond them stops the
   *               build.
   * \return The alternative, or VariantError::kWrongAlternative if it holds
   *         another.
   */
  template <size_t Index>
  Result<TypeAt<Index>> get() const {
    TypeAt<Index> const* const alternative{get_if<Index>()};
    if (alternative == nullptr) {
      return VariantError::kWrongAlternative;
    }
    return *alternative;
  }

  /*!
   * \brief Returns a copy of the alternative of type `Alternative`, or
   *        VariantError::kWrongAlternative.
   *
   * \tparam Alternative One of `Types`; any other stops the build.
   * \return The alternative, or VariantError::kWrongAlternative if it holds
   *         another.
   */
  template <typename Alternative>
  Result<Alternative> get() const {
    return get<IndexOf<Alternative>::kValue>();
  }

  /*!
   * \brief Destroys the alternative it holds, and makes the one at `Index` of
   *        `args` in its place, by its constructor.
   *
   * For an alternative that can be neither copied nor moved, which a value
   * cannot make. An aggregate without a constructor, as a message struct, is
   * made of its fields only from C++20; assign it as a value instead:
   * `event = KeyPress{3}`.
   *
   * \tparam Index Its index among `Types`, from 0; one beyond them stops the
   *               build.
   * \param[in] args What to make the alternative of, forwarded as taken.
   * \return The new alternative.
   *
   * \note An argument that refers into the alternative held is gone before it
   *       is used, as in the standard.
   */
  template <size_t Index, typename... Args>
  TypeAt<Index>& emplace(Args&&... args) & {
    state_.Destroy();
    // Without its const, as it is kept so.
    using Kept = internal::RemoveCv<TypeAt<Index>>;
    Kept* const place{__builtin_addressof(
        internal::AlternativeAt<Index>::Of(state_.storage))};
    // Parentheses, as the standard forwards arguments to a constructor (T-3).
    ::new (internal::InPlace{place}) Kept(static_cast<Args&&>(args)...);
    state_.active = static_cast<uint8_t>(Index);
    return *place;
  }

  /*!
   * \brief Destroys the alternative it holds, and makes the one of type
   *        `Alternative` of `args` in its place, by its constructor.
   *
   * \tparam Alternative One of `Types`; any other stops the build.
   * \param[in] args What to make the alternative of, forwarded as taken.
   * \return The new alternative.
   */
  template <typename Alternative, typename... Args>
  Alternative& emplace(Args&&... args) & {
    return emplace<IndexOf<Alternative>::kValue>(static_cast<Args&&>(args)...);
  }

  /*!
   * \brief Calls `visitor` with the alternative it holds, and returns what it
   *        returns.
   *
   * A visitor takes each alternative, as `Overload()` of a lambda for each
   * does, and returns one type for all; checked when compiled.
   *
   * \param[in] visitor What to call, with an `Alternative&`, through which it
   *                    may change the alternative.
   * \return What `visitor` returns.
   */
  template <typename Visitor>
  internal::VisitResult<Visitor, Types&...> visit(Visitor&& visitor) & {
    static_assert(internal::VisitsEach<Visitor, Types&...>::kValue, "");
    return OnActive::template Call<internal::VisitAlternative<Types...>>(
        state_.active, visitor, state_.storage);
  }

  /*!
   * \brief Calls `visitor` with the alternative it holds, and returns what it
   *        returns.
   *
   * \param[in] visitor What to call, with an `Alternative const&`; as for the
   *                    other.
   * \return What `visitor` returns.
   */
  template <typename Visitor>
  constexpr internal::VisitResult<Visitor, Types const&...> visit(
      Visitor&& visitor) const& {
    static_assert(internal::VisitsEach<Visitor, Types const&...>::kValue, "");
    return OnActive::template Call<internal::VisitAlternative<Types...>>(
        state_.active, visitor, state_.storage);
  }

  /*!
   * \brief Calls `visitor` with the alternative of a temporary variant, moved
   *        out, and returns what it returns, which is no reference.
   *
   * The alternative is an rvalue, so that a visitor that takes an
   * `Alternative&` does not compile, nor one that returns a reference, checked
   * when compiled: whether it took the alternative by `Alternative&&` or
   * `Alternative const&`, a reference it returned into it would dangle at the
   * end of the statement. A visitor that returns a value works:
   * `MakeEvent().visit(f)`.
   *
   * \param[in] visitor What to call, with an `Alternative&&`; as for the other.
   * \return What `visitor` returns.
   *
   * \stddiff `std::visit` takes a visitor that returns a reference into a
   *          temporary too, which dangles.
   */
  template <typename Visitor>
  internal::VisitResult<Visitor, Types&&...> visit(Visitor&& visitor) && {
    static_assert(internal::VisitsEach<Visitor, Types&&...>::kValue, "");
    static_assert(
        !internal::IsReference<
            internal::VisitResult<Visitor, Types&&...>>::kValue,
        "variant: visit of a temporary returns no reference, which would "
        "dangle");
    return OnActive::template Call<internal::VisitMovedAlternative<Types...>>(
        state_.active, visitor, state_.storage);
  }

  /*!
   * \brief Calls `visitor` with the alternative of a const temporary variant,
   *        and returns what it returns, which is no reference.
   *
   * As for one that is not const, so that a const temporary does not pass
   * through the `const&` overload (CodingStyle C-16).
   *
   * \param[in] visitor What to call, with an `Alternative const&&`; as for the
   *                    other.
   * \return What `visitor` returns.
   */
  template <typename Visitor>
  internal::VisitResult<Visitor, Types const&&...> visit(
      Visitor&& visitor) const&& {
    static_assert(internal::VisitsEach<Visitor, Types const&&...>::kValue, "");
    static_assert(!internal::IsReference<
                      internal::VisitResult<Visitor, Types const&&...>>::kValue,
                  "variant: visit of a temporary returns no reference, which "
                  "would dangle");
    return OnActive::template Call<internal::VisitMovedAlternative<Types...>>(
        state_.active, visitor, state_.storage);
  }

  /*!
   * \brief Returns whether `a` and `b` hold the same alternative, of equal
   *        values.
   *
   * \param[in] a A variant.
   * \param[in] b Another variant.
   */
  friend constexpr bool operator==(variant const& a, variant const& b) {
    return (a.state_.active == b.state_.active) &&
           OnActive::template Call<internal::EqualAlternatives>(
               a.state_.active, a.state_.storage, b.state_.storage);
  }

  /*!
   * \brief Returns whether `a` and `b` differ.
   *
   * \param[in] a A variant.
   * \param[in] b Another variant.
   */
  friend constexpr bool operator!=(variant const& a, variant const& b) {
    return !(a == b);
  }

 private:
  internal::VariantBase<internal::IsTrivialVariant<Types...>::kValue, Types...>
      state_;
};

}  // namespace utl

#endif  // UTL_SRC_UTL_VARIANT_H_
