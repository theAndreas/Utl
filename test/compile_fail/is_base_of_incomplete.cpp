// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * is_base_of asked in the class body of a base of the curiously recurring
 * template pattern, where the class that inherits it is not complete yet: no
 * answer to be had, so the build stops rather than say false.
 */

// Expected: incomplete type

#include <utl/type_traits.h>

template <typename Derived>
class Overlay {
  static_assert(utl::is_base_of<Overlay, Derived>::value,
                "Derived is the class that inherits Overlay");
};

class Clock : public Overlay<Clock> {};
