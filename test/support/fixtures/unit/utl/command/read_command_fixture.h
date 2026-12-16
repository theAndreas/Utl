// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the tests of test/unit/utl/command/read_command_test.cpp share.

#ifndef UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_COMMAND_READ_COMMAND_FIXTURE_H_
#define UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_COMMAND_READ_COMMAND_FIXTURE_H_

#include <stdint.h>
#include <utl/command/read_command.h>
#include <utl/string_view.h>

#include <string>

namespace utl_test {

using utl::Command;
using utl::kNoCommand;
using utl::ReadCommand;
using utl::string_view;

inline constexpr uint8_t kLast{12};

inline std::string Text(utl::string_view view) {
  return std::string(view.data(), view.size());
}

}  // namespace utl_test

#endif  // UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_COMMAND_READ_COMMAND_FIXTURE_H_
