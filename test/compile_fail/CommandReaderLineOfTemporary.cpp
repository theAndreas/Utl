// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The line of a temporary reader: the view would refer into a reader that is
// gone at the statement's end (coding-style.md C-16).
//
// Expected: deleted (member )?function [^(]*line

#include <utl/command/command_reader.h>
#include <utl/string_view.h>

// Declared only, as the case is only compiled.
utl::CommandReader<8> const MakeReader();

void Case() {
  utl::string_view const line{MakeReader().line()};
  static_cast<void>(line);
}
