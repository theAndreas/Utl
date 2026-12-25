// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * What the checks of SelfCheck share: the report of each check, and the
 * codes and lookups that several areas check against. One file per area,
 * check_*.cpp, holds its checks and an entry that setup() calls in order.
 */

#ifndef UTL_EXAMPLES_SELFCHECK_SELF_CHECK_H_
#define UTL_EXAMPLES_SELFCHECK_SELF_CHECK_H_

#include <Utl.h>
#include <stdint.h>

namespace self_check {

// Volatile, so that the compiler cannot fold the checks away.
extern utl::array<uint8_t volatile, 3> codes;

// Prints "pass <name>" or "FAIL <name>", and counts a failure.
void Check(bool passed, __FlashStringHelper const* name);

// The number of checks that failed so far.
uint8_t Failed();

// Prints `status` and ends the line.
void PrintStatus(utl::Status const& status);

// Returns codes[index], or BetaError::kFirst past the end.
utl::Result<uint8_t> GetCode(uint8_t index);

// Returns the index of the first code equal to `wanted`, or none.
utl::optional<uint8_t> FindCode(uint8_t wanted);

/*
 * The areas, in the order setup() calls them, which is the order of
 * SelfCheck.expected.
 *
 * Never inlined, so that each area has a frame of its own and only one of them
 * is on the stack at a time: with -flto, avr-gcc 7.3 inlined some of them into
 * setup(), which then held all their locals at once, under every other area.
 * CheckStack() measured how the compiler merged SelfCheck, not what the
 * library takes, and moved by 30 bytes when an area shrank.
 */
[[gnu::noinline]] void CheckErrors();            // check_error.cpp
[[gnu::noinline]] void CheckResults();           // check_result.cpp
[[gnu::noinline]] void CheckContainers();        // check_container.cpp
[[gnu::noinline]] void CheckOptionals();         // check_optional.cpp
[[gnu::noinline]] void CheckRustFluent();        // check_fluent.cpp
[[gnu::noinline]] void CheckReferenceWrapper();  // check_reference_wrapper.cpp
[[gnu::noinline]] void CheckFunctionRef();       // check_function_ref.cpp
[[gnu::noinline]] void CheckInplaceFunction();   // check_inplace_function.cpp
[[gnu::noinline]] void CheckVariant();           // check_variant.cpp
[[gnu::noinline]] void CheckTypeTraits();        // check_type_traits.cpp
[[gnu::noinline]] void CheckText();              // check_text.cpp
[[gnu::noinline]] void CheckFlashSpan();         // check_flash_span.cpp
[[gnu::noinline]] void CheckCommand();           // check_command.cpp
[[gnu::noinline]] void CheckSpscQueue();         // check_spsc_queue.cpp
[[gnu::noinline]] void CheckBit();               // check_bit.cpp
[[gnu::noinline]] void CheckNumericLimits();     // check_limits.cpp
[[gnu::noinline]] void CheckMath();              // check_math.cpp
[[gnu::noinline]] void CheckByte();              // check_byte.cpp
[[gnu::noinline]] void CheckMisuse();            // check_misuse.cpp

// Not an area: the interrupt of check_spsc_queue.cpp calls it.
void PushTick();

// The stack: painted first in setup(), checked last.
void PaintStack();  // check_stack.cpp
void CheckStack();  // check_stack.cpp

}  // namespace self_check

#endif  // UTL_EXAMPLES_SELFCHECK_SELF_CHECK_H_
