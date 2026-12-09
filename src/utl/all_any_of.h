// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*!
 * \file
 * \brief Whether every element of a range, or one of them, has a property:
 *        std::all_of() and std::any_of(), which avr-gcc lacks with the rest of
 *        the standard library.
 */

#ifndef UTL_SRC_UTL_ALL_ANY_OF_H_
#define UTL_SRC_UTL_ALL_ANY_OF_H_

#include "utl/internal/constexpr14.h"

namespace utl {

/*! \cond */
// What a sketch does not see: the one search both algorithms are.
namespace internal {

/*
 * Whether an element of [first, last) gives `answer`. The result is converted
 * by a cast, as the standard asks only that it convert in a condition: a type
 * whose operator bool is explicit, as utl::optional, is a result as well.
 */
template <typename Iterator, typename Predicate>
UTL_CONSTEXPR14 bool HasElementAnswering(Iterator first, Iterator last,
                                         Predicate& predicate, bool answer) {
  while (first != last) {
    if (static_cast<bool>(predicate(*first)) == answer) {
      return true;
    }
    ++first;
  }
  return false;
}

}  // namespace internal
/*! \endcond */

/*!
 * \brief Returns whether `predicate` holds for every element of [`first`,
 *        `last`), as std::all_of().
 *
 * \code{.cpp}
 * bool const all_off{utl::all_of(levels.begin(), levels.end(),
 *                                [](uint8_t level) { return level == 0u; })};
 * \endcode
 *
 * \tparam Iterator An iterator that reads the elements, as a pointer.
 * \tparam Predicate What takes an element and gives what converts to a bool: a
 *                   function, a lambda or an object with an operator().
 * \param[in] first The first element.
 * \param[in] last One past the last element.
 * \param[in] predicate The property, called once for each element up to the
 *                      first that lacks it.
 * \return True if every element has the property, true for an empty range;
 *         false at the first that lacks it.
 * \pre `last` is reached from `first` by `++`.
 *
 * \stddiff `constexpr` from C++14, which allows the loop, where the standard's
 *          is so from C++20; in a build of gnu++11, as the Arduino IDE's, a
 *          plain function.
 */
template <typename Iterator, typename Predicate>
UTL_CONSTEXPR14 bool all_of(Iterator first, Iterator last,
                            Predicate predicate) {
  return !internal::HasElementAnswering(first, last, predicate, false);
}

/*!
 * \brief Returns whether `predicate` holds for an element of [`first`, `last`),
 *        as std::any_of().
 *
 * \code{.cpp}
 * bool const any_pressed{utl::any_of(keys.begin(), keys.end(), IsPressed)};
 * \endcode
 *
 * \tparam Iterator An iterator that reads the elements, as for all_of().
 * \tparam Predicate What takes an element and gives what converts to a bool, as
 *                   for all_of().
 * \param[in] first The first element.
 * \param[in] last One past the last element.
 * \param[in] predicate The property, called once for each element up to the
 *                      first that has it.
 * \return True at the first element that has the property; false if none has
 *         it, false for an empty range.
 * \pre `last` is reached from `first` by `++`.
 *
 * \stddiff `constexpr` from C++14, as all_of().
 */
template <typename Iterator, typename Predicate>
UTL_CONSTEXPR14 bool any_of(Iterator first, Iterator last,
                            Predicate predicate) {
  return internal::HasElementAnswering(first, last, predicate, true);
}

}  // namespace utl

#endif  // UTL_SRC_UTL_ALL_ANY_OF_H_
