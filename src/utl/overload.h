// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*!
 * \file
 * \brief Several lambdas as one object to call, as overloads of one function:
 *        the `overloaded` of C++17's examples, for gnu++11.
 */

#ifndef UTL_SRC_UTL_OVERLOAD_H_
#define UTL_SRC_UTL_OVERLOAD_H_

namespace utl {

/*! \cond */
// What a sketch does not see: the object Overload() returns.
namespace internal {

/*
 * Derives from each callable and brings in its operator(), so that a call
 * chooses among all of them as among overloads. Against C-8, which reuses a
 * class by holding it: the operator() of a member takes no part in the
 * overload resolution of a call, that of a base does. C++17 writes it as an
 * aggregate with `using Fs::operator()...`; gnu++11 has neither, so one base
 * after the other.
 */
template <typename... Fs>
struct Overloaded;

template <typename F>
struct Overloaded<F> : F {
  constexpr explicit Overloaded(F const& f) : F{f} {}

  using F::operator();
};

// Two bases at each step: the callable, and the overloads of the rest.
template <typename F, typename... Rest>
// NOLINTNEXTLINE(misc-multiple-inheritance): C-8, the idiom itself, as above
struct Overloaded<F, Rest...> : F, Overloaded<Rest...> {
  constexpr explicit Overloaded(F const& f, Rest const&... rest)
      : F{f}, Overloaded<Rest...>{rest...} {}

  using F::operator();
  using Overloaded<Rest...>::operator();
};

}  // namespace internal
/*! \endcond */

/*!
 * \brief Returns one object to call made of `fs`, whose call is that of the one
 *        among them that takes the arguments best, as among overloads.
 *
 * Above all a visitor of a variant, a lambda for each alternative:
 *
 * \code{.cpp}
 * event.visit(utl::Overload(
 *     [](KeyPress const& press) { Enter(press.key); },
 *     [](Tick const& tick) { Blink(tick.ms); }));
 * \endcode
 *
 * It holds a copy of each, and is as large as their captures together.
 *
 * \tparam Fs The types of the callables: lambdas or classes with `operator()`,
 *            not function pointers, which a class cannot derive from.
 * \param[in] fs The callables, copied.
 * \return The object to call, of a type of its own; keep it in `auto`.
 *
 * \stddiff The standard has none; C++17 writes it in two lines that gnu++11
 *          does not have.
 */
template <typename... Fs>
constexpr internal::Overloaded<Fs...> Overload(Fs const&... fs) {
  return internal::Overloaded<Fs...>{fs...};
}

}  // namespace utl

#endif  // UTL_SRC_UTL_OVERLOAD_H_
