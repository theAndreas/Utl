// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*!
 * \file
 * \brief What a sketch asks of a type: std::is_base_of, std::is_same,
 *        std::is_default_constructible and std::conjunction, of
 *        `<type_traits>`, which avr-gcc lacks with the rest of the standard
 *        library.
 *
 * Named after the standard's header, not after its class as F-3 asks, so that
 * a reader finds it where the standard has it.
 */

#ifndef UTL_SRC_UTL_TYPE_TRAITS_H_
#define UTL_SRC_UTL_TYPE_TRAITS_H_

#include <stdint.h>

#include "utl/internal/type_traits.h"

namespace utl {

/*!
 * \brief Whether `Base` is a base of `Derived`, or the same class, not a union,
 *        as std::is_base_of.
 *
 * For a base of the curiously recurring template pattern, which asserts that
 * the class it is given is the one that inherits it. In its constructor, as in
 * its class body `Derived` is not complete yet:
 *
 * \code{.cpp}
 * template <typename Derived>
 * class Overlay {
 *  private:
 *   Overlay() {
 *     static_assert(utl::is_base_of<Overlay, Derived>::value,
 *                   "Derived is the class that inherits Overlay");
 *   }
 *   friend Derived;
 * };
 * \endcode
 *
 * \tparam Base The class that may be the base.
 * \tparam Derived The class that may derive from it.
 *
 * \pre `Derived` is complete, where it is a class other than `Base`; of an
 *      incomplete one the build stops.
 *
 * \stddiff The member value alone: no `type`, `value_type`, conversion to bool
 *          or `operator()`, and no is_base_of_v, which needs C++14.
 */
template <typename Base, typename Derived>
struct is_base_of {
  /*!
   * \brief Whether `Base` is a base of `Derived`, a private or an ambiguous one
   *        as well, or the same class, not a union.
   */
  static constexpr bool value{__is_base_of(Base, Derived)};
};

/*! \cond */
#if __cplusplus < 201703L
// Before C++17, for a value passed by reference, as to Min().
template <typename Base, typename Derived>
constexpr bool is_base_of<Base, Derived>::value;
#endif
/*! \endcond */

/*!
 * \brief Whether `A` and `B` are the same type, as std::is_same.
 *
 * `const` and `volatile` count: `int` and `int const` are two types.
 *
 * \code{.cpp}
 * static_assert(utl::is_same<decltype(sensor.Read()), uint16_t>::value,
 *               "Read() returns a uint16_t");
 * \endcode
 *
 * \tparam A The first type.
 * \tparam B The second type.
 *
 * \stddiff The member value alone, as of is_base_of.
 */
template <typename A, typename B>
struct is_same {
  /*! \brief Whether `A` and `B` are the same type. */
  static constexpr bool value{internal::IsSame<A, B>::kValue};
};

/*! \cond */
namespace internal {

/*
 * Whether T() makes a T. By overloads, not by the compiler's
 * __is_constructible, which avr-gcc 7.3 has not. Void is asked first, as void()
 * is an expression too, though it makes nothing.
 */
template <typename T>
class IsMadeOfNothing {
  // Taken where Candidate() compiles, as a uint8_t is one before it converts.
  template <typename Candidate, typename = decltype(Candidate())>
  static constexpr bool Check(uint8_t /*preferred*/) {
    return true;
  }
  template <typename Candidate>
  static constexpr bool Check(uint16_t /*otherwise*/) {
    return false;
  }

 public:
  static constexpr bool kValue{!IsVoid<T>::kValue && Check<T>(uint8_t{0u})};
};

}  // namespace internal
/*! \endcond */

/*!
 * \brief Whether a `T` can be made of nothing, as `T()`, as
 *        std::is_default_constructible.
 *
 * For a template that makes a `T` of its own, to say so in words where it
 * cannot:
 *
 * \code{.cpp}
 * static_assert(utl::is_default_constructible<State>::value,
 *               "State has a default constructor");
 * \endcode
 *
 * \tparam T The type.
 *
 * \pre `T` is complete, or void; of an incomplete class the answer is false.
 *
 * \stddiff The member value alone, as of is_base_of. False of an array, which
 *          `T()` does not make, where the standard asks its element.
 */
template <typename T>
struct is_default_constructible {
  /*! \brief Whether `T()` makes a `T`. */
  static constexpr bool value{internal::IsMadeOfNothing<T>::kValue};
};

/*! \cond */
template <typename... Traits>
struct conjunction;

namespace internal {

// The traits after one that holds; after one that fails none is looked at.
template <bool FirstHolds, typename... Rest>
struct ConjunctionAfter {
  static constexpr bool kValue{false};
};
template <typename... Rest>
struct ConjunctionAfter<true, Rest...> {
  static constexpr bool kValue{conjunction<Rest...>::value};
};

}  // namespace internal
/*! \endcond */

/*!
 * \brief Whether each of `Traits` holds, as std::conjunction of C++17; true of
 *        none.
 *
 * For a property that every type of a parameter pack is to have:
 *
 * \code{.cpp}
 * static_assert(
 *     utl::conjunction<utl::is_default_constructible<States>...>::value,
 *     "each state has a default constructor");
 * \endcode
 *
 * It stops at the first that fails: those after it are not instantiated, so
 * that one may ask what would not compile where an earlier one fails.
 *
 * \tparam Traits The traits, each with a member `value` that converts to bool.
 *
 * \stddiff The member value alone, a bool; it does not derive from the trait
 *          that decides it, so it has none of that one's other members.
 */
template <typename... Traits>
struct conjunction {
  /*! \brief Whether each of `Traits` holds. */
  static constexpr bool value{true};
};

/*! \cond */
template <typename First, typename... Rest>
struct conjunction<First, Rest...> {
  static constexpr bool value{
      internal::ConjunctionAfter<static_cast<bool>(First::value),
                                 Rest...>::kValue};
};

#if __cplusplus < 201703L
// As for is_base_of.
template <typename A, typename B>
constexpr bool is_same<A, B>::value;
template <typename T>
constexpr bool is_default_constructible<T>::value;
template <typename... Traits>
constexpr bool conjunction<Traits...>::value;
template <typename First, typename... Rest>
constexpr bool conjunction<First, Rest...>::value;
#endif
/*! \endcond */

}  // namespace utl

#endif  // UTL_SRC_UTL_TYPE_TRAITS_H_
