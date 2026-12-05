// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*!
 * \file
 * \brief An enum's value as its underlying type: std::to_underlying() of C++23,
 *        for gnu++11.
 */

#ifndef UTL_SRC_UTL_UTILITY_H_
#define UTL_SRC_UTL_UTILITY_H_

namespace utl {

/*! \cond */
// What a sketch does not see: the type to_underlying() returns.
namespace internal {

/*
 * std::underlying_type: the compiler's __underlying_type, which the standard
 * library's is built on, as avr-gcc has no <type_traits>. The static_assert
 * comes first, so that an integer passed for an enum is reported in words of
 * its own before the compiler's.
 */
template <typename Enum>
struct UnderlyingTypeImpl {
  static_assert(__is_enum(Enum),
                "to_underlying: only an enum has an underlying type");
  using Type = __underlying_type(Enum);
};

template <typename Enum>
using UnderlyingType = typename UnderlyingTypeImpl<Enum>::Type;

}  // namespace internal
/*! \endcond */

/*!
 * \brief Returns `value` as the type that holds the enum's values, as
 *        std::to_underlying().
 *
 * The number of an `enum class`, which converts to none of itself:
 *
 * \code{.cpp}
 * enum class Mode : uint8_t { kOff, kOn };
 * uint8_t const index{utl::to_underlying(Mode::kOn)};  // 1
 * \endcode
 *
 * \tparam Enum An enum, scoped or not; checked when compiled.
 * \param[in] value A value of the enum, named by it or not.
 * \return The value as the enum's underlying type, `uint8_t` for one of
 *         `uint8_t`, its sign kept for one of a signed type.
 *
 * \stddiff Of a type that is no enum, the build stops at a static_assert that
 *          says why, where std::to_underlying() has no underlying type to name
 *          and leaves the overload set; generic code that asks whether a call
 *          compiles cannot ask it of this one.
 */
template <typename Enum>
constexpr internal::UnderlyingType<Enum> to_underlying(Enum value) noexcept {
  return static_cast<internal::UnderlyingType<Enum>>(value);
}

}  // namespace utl

#endif  // UTL_SRC_UTL_UTILITY_H_
