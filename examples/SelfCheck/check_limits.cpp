// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * numeric_limits in gnu++11, where a member whose address is taken wants a
 * definition outside its class, or SelfCheck does not link. Its values on the
 * AVR are checked when compiled, in check_sizes.cpp.
 */

#include <Utl.h>

#include "self_check.h"

namespace self_check {
namespace {

// The addresses, kept in a volatile, so that no optimization can drop them:
// each member is odr-used for certain, and the linker has to find it.
int const* const volatile kDigitsOfInt{&utl::numeric_limits<int>::digits};
bool const* const volatile kIsSignedOfDouble{
    &utl::numeric_limits<double>::is_signed};

}  // namespace

void CheckNumericLimits() {
  Check((*kDigitsOfInt == 15) && *kIsSignedOfDouble,
        F("numeric_limits: its members by their address"));
}

}  // namespace self_check
