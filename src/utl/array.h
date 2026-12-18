// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*!
 * \file
 * \brief std::array, which avr-gcc lacks, with at() returning a Result.
 */

#ifndef UTL_SRC_UTL_ARRAY_H_
#define UTL_SRC_UTL_ARRAY_H_

#include <stddef.h>

#include "utl/index_error.h"
#include "utl/internal/type_traits.h"
#include "utl/misuse.h"
#include "utl/result.h"

namespace utl {

/*!
 * \brief A C array of N elements that knows its size.
 *
 * It is copied and compared as a whole, and goes through a range-based `for`:
 *
 * \code{.cpp}
 * utl::array<uint8_t, 3> rows{{0x18, 0x3c, 0x18}};
 * for (uint8_t row : rows) { ... }
 * rows.at(5).ValueOr(0);  // 0, as 5 lies beyond the end
 * \endcode
 *
 * It follows std::array and keeps its names, so that code written for
 * std::array compiles with it. A struct with a public member, as std::array
 * is: so it is an aggregate, is initialized as a C array is, and can lie in
 * `PROGMEM` as one.
 *
 * \tparam T The type of the elements.
 * \tparam N The number of elements; one of none is array<T, 0> below.
 *
 * \stddiff at() returns a Result with IndexError::kOutOfRange where
 *          std::array::at() throws, as a sketch is built without exceptions. Of
 *          a temporary array, operator[], front() and back() give a copy, and
 *          data() and the iterators do not compile, where the standard gives
 *          what dangles at the end of the statement.
 */
template <typename T, size_t N>
struct array {
  using value_type = T;             /*!< The type of an element. */
  using size_type = size_t;         /*!< The type of a size. */
  using reference = T&;             /*!< A reference to an element. */
  using const_reference = T const&; /*!< One that cannot write. */
  using pointer = T*;               /*!< A pointer to an element. */
  using const_pointer = T const*;   /*!< One that cannot write. */
  using iterator = T*;              /*!< An iterator, a pointer. */
  using const_iterator = T const*;  /*!< One that cannot write. */

  /*!
   * \brief The elements.
   *
   * Public, so that the array is an aggregate; use the functions below rather
   * than this member.
   */
  T elements[N];  // NOLINT(modernize-avoid-c-arrays)

  /*! \brief Returns the number of elements, N. */
  constexpr size_type size() const { return N; }

  /*! \brief Returns the number of elements, N, as std::array does. */
  constexpr size_type max_size() const { return N; }

  /*! \brief Returns false: this array has N elements, N above 0. */
  constexpr bool empty() const { return false; }

  /*!
   * \brief Returns the element at `index`, unchecked.
   *
   * \param[in] index The position, from 0.
   * \pre `index` < N. Beyond the end the access is undefined; with
   *      `UTL_CHECK_ACCESS` at 1 it is reported first, as Misuse::kIndex.
   */
  reference operator[](size_type index) & {
    return static_cast<void>(internal::Check(index < N, Misuse::kIndex)),
           elements[index];
  }

  /*! \copydoc operator[](size_type) & */
  constexpr const_reference operator[](size_type index) const& {
    return static_cast<void>(internal::Check(index < N, Misuse::kIndex)),
           elements[index];
  }

  /*!
   * \brief Returns the element at `index` of a temporary array, moved out of
   *        it, as a reference into it would dangle.
   *
   * \param[in] index The position, from 0.
   * \pre `index` < N, as for the others.
   */
  internal::RemoveCv<T> operator[](size_type index) && {
    return static_cast<void>(internal::Check(index < N, Misuse::kIndex)),
           static_cast<T&&>(elements[index]);
  }

  /*! \brief Deleted: of a temporary array, it would dangle. */
  const_reference operator[](size_type index) const&& = delete;

  /*!
   * \brief Returns the element at `index`, or IndexError::kOutOfRange.
   *
   * A copy, as a Result holds a value. To write, check the index and use
   * operator[].
   *
   * \param[in] index The position, from 0.
   * \return The element, or IndexError::kOutOfRange if `index` >= N.
   *
   * \stddiff Returns a Result where std::array::at() throws std::out_of_range.
   */
  Result<internal::RemoveCv<T>> at(size_type index) const {
    if (index >= N) {
      return IndexError::kOutOfRange;
    }
    return elements[index];
  }

  /*! \brief Returns the first element. */
  reference front() & { return elements[0]; }

  /*! \copydoc front() */
  constexpr const_reference front() const& { return elements[0]; }

  /*! \brief Returns the first element of a temporary array, moved out. */
  internal::RemoveCv<T> front() && { return static_cast<T&&>(elements[0]); }

  /*! \brief Deleted: of a temporary array, it would dangle. */
  const_reference front() const&& = delete;

  /*! \brief Returns the last element. */
  reference back() & { return elements[N - 1]; }

  /*! \copydoc back() */
  constexpr const_reference back() const& { return elements[N - 1]; }

  /*! \brief Returns the last element of a temporary array, moved out. */
  internal::RemoveCv<T> back() && { return static_cast<T&&>(elements[N - 1]); }

  /*! \brief Deleted: of a temporary array, it would dangle. */
  const_reference back() const&& = delete;

  /*! \brief Returns the address of the first element. */
  pointer data() & { return elements; }

  /*! \copydoc data() */
  constexpr const_pointer data() const& { return elements; }

  /*! \brief Deleted: of a temporary array, it would dangle. */
  const_pointer data() const&& = delete;

  /*! \brief Returns an iterator to the first element. */
  iterator begin() & { return elements; }

  /*! \copydoc begin() */
  constexpr const_iterator begin() const& { return elements; }

  /*! \brief Deleted: of a temporary array, it would dangle. */
  const_iterator begin() const&& = delete;

  /*! \brief Returns an iterator to the first element that cannot write. */
  constexpr const_iterator cbegin() const& { return elements; }

  /*! \brief Deleted: of a temporary array, it would dangle. */
  const_iterator cbegin() const&& = delete;

  /*! \brief Returns an iterator past the last element. */
  iterator end() & { return elements + N; }

  /*! \copydoc end() */
  constexpr const_iterator end() const& { return elements + N; }

  /*! \brief Deleted: of a temporary array, it would dangle. */
  const_iterator end() const&& = delete;

  /*! \brief Returns an iterator past the last element that cannot write. */
  constexpr const_iterator cend() const& { return elements + N; }

  /*! \brief Deleted: of a temporary array, it would dangle. */
  const_iterator cend() const&& = delete;

  /*!
   * \brief Sets every element to `value`.
   *
   * \param[in] value The value to set.
   */
  void fill(T const& value) {
    for (T& element : elements) {
      element = value;
    }
  }

  /*!
   * \brief Returns whether `a` and `b` hold equal elements, one by one.
   *
   * \param[in] a An array.
   * \param[in] b Another array of the same type and size.
   */
  friend bool operator==(array const& a, array const& b) {
    for (size_t index{0}; index < N; ++index) {
      if (!(a[index] == b[index])) {
        return false;
      }
    }
    return true;
  }

  /*!
   * \brief Returns whether `a` and `b` differ in an element.
   *
   * \param[in] a An array.
   * \param[in] b Another array of the same type and size.
   */
  friend bool operator!=(array const& a, array const& b) { return !(a == b); }
};

/*!
 * \brief An array of no elements, as a table that a configuration leaves empty:
 *        generic code written for an array of N compiles for none too.
 *
 * \code{.cpp}
 * constexpr utl::array<Option, 0> kOptions PROGMEM{};
 * for (Option const option : utl::flash_span<Option>{kOptions}) { ... }  //
 * never
 * \endcode
 *
 * Its size() is 0, empty() is true, begin() is end(), at() returns
 * IndexError::kOutOfRange, fill() changes nothing, and two are always equal.
 * As a C array of no elements is ill-formed, its member is an empty struct,
 * which takes `{}` as the elements of one of N take their values, so that
 * `array<T, 0>{{}}` and make_array<T>() of no values compile; data() is a null
 * pointer. It still takes a byte, as every object does.
 *
 * \tparam T The type the elements would have.
 *
 * \stddiff operator[], front() and back() do not compile, where the standard
 *          leaves them undefined, as there is no element to give. at() returns
 *          a Result, and data() and the iterators of a temporary do not
 *          compile, as for an array of N, so that code behaves alike for every
 *          N.
 */
template <typename T>
struct array<T, 0> {
  using value_type = T;             /*!< The type of an element. */
  using size_type = size_t;         /*!< The type of a size. */
  using reference = T&;             /*!< A reference to an element. */
  using const_reference = T const&; /*!< One that cannot write. */
  using pointer = T*;               /*!< A pointer to an element. */
  using const_pointer = T const*;   /*!< One that cannot write. */
  using iterator = T*;              /*!< An iterator, a pointer. */
  using const_iterator = T const*;  /*!< One that cannot write. */

  /*! \brief What stands in for the elements: nothing. */
  struct None {};

  /*!
   * \brief The elements, of which there are none.
   *
   * Public, so that the array is an aggregate, as one of N is.
   */
  None elements;

  /*! \brief Returns the number of elements, 0. */
  constexpr size_type size() const { return 0; }

  /*! \brief Returns the number of elements, 0, as std::array does. */
  constexpr size_type max_size() const { return 0; }

  /*! \brief Returns true: the array has no element. */
  constexpr bool empty() const { return true; }

  /*!
   * \brief Returns IndexError::kOutOfRange, as no index lies within.
   *
   * \stddiff Returns a Result where std::array::at() throws std::out_of_range.
   */
  constexpr Result<internal::RemoveCv<T>> at(size_type /*index*/) const {
    return IndexError::kOutOfRange;
  }

  /*! \brief Returns a null pointer, as there is no element. */
  pointer data() & { return nullptr; }

  /*! \copydoc data() */
  constexpr const_pointer data() const& { return nullptr; }

  /*! \brief Deleted, so that a temporary behaves as one of N does. */
  const_pointer data() const&& = delete;

  /*! \brief Returns an iterator that is end(). */
  iterator begin() & { return nullptr; }

  /*! \copydoc begin() */
  constexpr const_iterator begin() const& { return nullptr; }

  /*! \brief Deleted, so that a temporary behaves as one of N does. */
  const_iterator begin() const&& = delete;

  /*! \brief Returns an iterator that cannot write and is cend(). */
  constexpr const_iterator cbegin() const& { return nullptr; }

  /*! \brief Deleted, so that a temporary behaves as one of N does. */
  const_iterator cbegin() const&& = delete;

  /*! \brief Returns an iterator past the last element, which is begin(). */
  iterator end() & { return nullptr; }

  /*! \copydoc end() */
  constexpr const_iterator end() const& { return nullptr; }

  /*! \brief Deleted, so that a temporary behaves as one of N does. */
  const_iterator end() const&& = delete;

  /*! \brief Returns an iterator that cannot write and is cbegin(). */
  constexpr const_iterator cend() const& { return nullptr; }

  /*! \brief Deleted, so that a temporary behaves as one of N does. */
  const_iterator cend() const&& = delete;

  /*! \brief Does nothing, as there is no element to set. */
  void fill(T const& /*value*/) {}

  /*! \brief Returns true: two arrays of no elements hold the same. */
  friend constexpr bool operator==(array const& /*a*/, array const& /*b*/) {
    return true;
  }

  /*! \brief Returns false: two arrays of no elements never differ. */
  friend constexpr bool operator!=(array const& /*a*/, array const& /*b*/) {
    return false;
  }
};

/*!
 * \brief Returns an array of its arguments, with the type and the size taken
 *        from them.
 *
 * What `std::array a = {...}` deduces from C++17 on, and gnu++11 cannot. As
 * `std::experimental::make_array`, the type is that of the first argument,
 * after an array decays to a pointer; the others have to convert to it without
 * narrowing, checked when compiled.
 *
 * \code{.cpp}
 * constexpr auto kPins{utl::make_array(uint8_t{2}, uint8_t{3})};
 * constexpr auto kMessages PROGMEM{utl::make_array(kNackText, kTimeoutText)};
 * \endcode
 *
 * \note A table in `PROGMEM` has to be `constexpr`, so that it is complete when
 *       compiled: initialized at start-up, it would be written to flash, which
 *       fails without a word.
 *
 * \param[in] first The first element, which gives the type.
 * \param[in] rest The other elements.
 */
template <typename T, typename... Ts, typename = internal::BracedFrom<T, Ts...>>
constexpr array<T, 1 + sizeof...(Ts)> make_array(T first, Ts... rest) {
  /*
   * Arduino compiles with -fpermissive -Wno-error=narrowing, so
   * `{first, rest...}` alone would only warn on make_array(1, 2.5); the test in
   * the template arguments makes it an error, as GCC keeps narrowing ill-formed
   * where it decides whether a template applies.
   */
  return {{first, rest...}};
}

namespace internal {

/*
 * Declared only: make_array<Element>() calls it for a value that does not fit,
 * and a call of a function that is not constexpr ends the evaluation when
 * compiling with an error that names it.
 */
template <typename Element>
Element ValueOutOfRange();

/*
 * Whether `value` is below 0, without comparing a type that has no sign with 0,
 * which -Wtype-limits reports. Not SignOf of internal/charconv.h, which would
 * bring that header's error group and its own findings into every array.
 */
template <typename Value>
constexpr bool IsNegative(Value value) {
  return (value != Value{0}) && !(value > Value{0});
}

/*
 * An element of make_array<Element>() made of a value that would narrow, a
 * number, which has to come back from the element as it was, sign included: -1
 * is 255 as a uint8_t, and 255 back is no -1.
 */
template <typename Element, typename Value, typename = void>
struct ArrayElement {
  static constexpr bool Fits(Value value) {
    return (static_cast<Value>(static_cast<Element>(value)) == value) &&
           (IsNegative(value) == IsNegative(static_cast<Element>(value)));
  }

  static constexpr Element Of(Value value) {
    return Fits(value) ? static_cast<Element>(value)
                       : ValueOutOfRange<Element>();
  }
};

/*
 * A value that becomes an Element without narrowing is taken as it is: an
 * Element already, a smaller number, or a char* for a char const*, which the
 * check above could not cast back.
 */
template <typename Element, typename Value>
struct ArrayElement<Element, Value, BracedFrom<Element, Value>> {
  static constexpr Element Of(Value const& value) { return value; }
};

}  // namespace internal

/*!
 * \brief Returns an array of `Element` of its arguments, with the size taken
 *        from them.
 *
 * For a table whose values are written as numbers, as a font or a bitmap: a
 * literal such as `0x3C` is an `int`, which make_array() above would take as
 * the type, or refuse after a first `uint8_t` as narrowing.
 *
 * \code{.cpp}
 * constexpr auto kHeart PROGMEM{
 *     utl::make_array<uint8_t>(0x0C, 0x1E, 0x3C, 0x1E, 0x0C)};
 * \endcode
 *
 * A value that does not fit `Element`, as 256 or -1 for a `uint8_t`, stops
 * the build with an error that names `ValueOutOfRange`, also in a sketch,
 * which Arduino compiles with `-Wno-error=narrowing`, so that braces would only
 * warn. Where the first argument is an `Element` already and the others
 * convert to one without narrowing, C++ picks make_array() above as the more
 * specialized, which makes the same array.
 *
 * \note For values known when compiling, as a table in `PROGMEM` has to be
 *       made: initialized at start-up, it would be written to flash, which
 *       fails without a word.
 *
 * \tparam Element The type of the elements, which cannot be left out.
 * \param[in] values The elements, each what becomes an `Element` without
 *                   narrowing, as a `char*` for a `char const*`, or a number
 *                   that fits one.
 *
 * \stddiff `std::experimental::make_array<D>()` refuses a number of another
 *          type even where it fits, so that every value of a font would have to
 *          be written as a `uint8_t`.
 */
template <typename Element, typename... Values>
constexpr array<Element, sizeof...(Values)> make_array(Values... values) {
  return {{internal::ArrayElement<Element, Values>::Of(values)...}};
}

}  // namespace utl

#endif  // UTL_SRC_UTL_ARRAY_H_
