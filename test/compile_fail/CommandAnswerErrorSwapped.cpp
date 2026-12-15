// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// An error with its option and its code swapped, which would print the
// option's char as the code (coding-style.md FN-16).
//
// Expected: deleted (member )?function [^(]*PrintError

#include <Arduino.h>
#include <stdint.h>
#include <utl/command/command_answer.h>

void Case(Print& out, uint8_t code) {
  utl::CommandAnswer answer{out};
  answer.PrintError('B', code);
}
