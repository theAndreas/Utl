// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*!
 * \file
 * \brief What a sketch asks of a type: std::is_base_of, of `<type_traits>`,
 *        which avr-gcc lacks with the rest of the standard library.
 *
 * Named after the standard's header, not after its class as F-3 asks, so that
 * a reader finds it where the standard has it.
 */

#ifndef UTL_SRC_UTL_TYPE_TRAITS_H_
#define UTL_SRC_UTL_TYPE_TRAITS_H_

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

}  // namespace utl

#endif  // UTL_SRC_UTL_TYPE_TRAITS_H_
