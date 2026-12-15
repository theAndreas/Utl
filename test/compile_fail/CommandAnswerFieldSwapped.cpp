// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// A field with its value and its name swapped, which would print the value's
// char as the name (coding-style.md FN-16).
//
// Expected: deleted (member )?function [^(]*PrintField

#include <Arduino.h>
#include <stdint.h>
#include <utl/command/command_answer.h>

void Case(Print& out, uint16_t level) {
  utl::CommandAnswer answer{out};
  answer.PrintField(level, 'B');
}
