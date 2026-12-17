// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// A field of a char, which is most likely a name in the place of the value,
// not a number to print as its code (coding-style.md FN-16).
//
// Expected: deleted (member )?function [^(]*PrintField

#include <Arduino.h>
#include <utl/command/command_answer.h>

void Case(Print& out) {
  utl::CommandAnswer answer{out};
  answer.PrintField('A', 'B');
}
