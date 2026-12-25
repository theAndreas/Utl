// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * The traits in gnu++11, where the value of one wants a definition outside the
 * class once its address is taken, or SelfCheck does not link; and is_base_of
 * as a base of the curiously recurring template pattern asserts with it.
 */

#include <Utl.h>

#include "self_check.h"

namespace self_check {
namespace {

template <typename Derived>
class Counted {
 private:
  // Private, so that only Derived makes one; the assertion checks that
  // Derived is the class that inherits it, not another that names it.
  Counted() {
    static_assert(utl::is_base_of<Counted, Derived>::value,
                  "Derived is the class that inherits Counted");
  }
  friend Derived;
};

class Sensor : public Counted<Sensor> {};

// The address, kept in a volatile, so that no optimization can drop it: the
// value is odr-used for certain, and the linker has to find it.
bool const* const volatile kSensorIsCounted{
    &utl::is_base_of<Counted<Sensor>, Sensor>::value};
bool const* const volatile kIntIsInt{&utl::is_same<int, int>::value};
bool const* const volatile kIntIsMade{
    &utl::is_default_constructible<int>::value};
bool const* const volatile kBothHold{
    &utl::conjunction<utl::is_same<int, int>,
                      utl::is_default_constructible<int>>::value};
bool const* const volatile kNoneHolds{&utl::conjunction<>::value};

}  // namespace

void CheckTypeTraits() {
  /*
   * The one object, which instantiates Counted() and its assertion. Without
   * braces: from C++17 Sensor is an aggregate, and {} would make its base in
   * this function, which is no friend of it.
   */
  Sensor const sensor;
  static_cast<void>(sensor);
  Check(*kSensorIsCounted, F("is_base_of's value links by its address"));
  bool const others{*kIntIsInt && *kIntIsMade && *kBothHold && *kNoneHolds};
  Check(others, F("the other traits' values link by their address"));
}

}  // namespace self_check
