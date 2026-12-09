// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*!
 * \file
 * \brief `constexpr` for a function whose body has a loop, where the standard
 *        allows it; not part of the API.
 */

#ifndef UTL_SRC_UTL_INTERNAL_CONSTEXPR14_H_
#define UTL_SRC_UTL_INTERNAL_CONSTEXPR14_H_

/*
 * C++14 lets a constexpr function loop; C++11 allows it one return, so that
 * a loop could only be written as a recursion, which coding-style.md FN-6
 * forbids. Such a function is constexpr where the build is C++14 or later, and
 * a plain function in a sketch of gnu++11. A macro, as only the preprocessor
 * asks the standard of the build (coding-style.md T-6).
 */
#if __cplusplus >= 201402L
#define UTL_CONSTEXPR14 constexpr
#else
#define UTL_CONSTEXPR14
#endif

#endif  // UTL_SRC_UTL_INTERNAL_CONSTEXPR14_H_
