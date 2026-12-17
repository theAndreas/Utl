// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the tests of test/unit/utl/command/command_answer_test.cpp share.

#ifndef UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_COMMAND_COMMAND_ANSWER_FIXTURE_H_
#define UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_COMMAND_COMMAND_ANSWER_FIXTURE_H_

#include <gtest/gtest.h>
#include <utl/command/command_answer.h>
#include <utl/command/command_error.h>

#include <string>

#include "test/support/case_name.h"
#include "test/support/string_print.h"

namespace utl_test {

using utl::CommandAnswer;
using utl::CommandError;
using utl::ErrorSource;

// A case of a field of a number: what it prints, and the line it gives.
struct NumberFieldCase {
  char const* name;
  void (*print)(CommandAnswer& answer);
  char const* expected;
};

class CommandAnswerNumberTest
    : public ::testing::TestWithParam<NumberFieldCase> {};

// The line `print` gives on an answer of its own.
inline std::string LineOf(void (*print)(CommandAnswer& answer)) {
  StringPrint out;
  CommandAnswer answer{out};
  print(answer);
  return out.text;
}

}  // namespace utl_test

#endif  // UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_COMMAND_COMMAND_ANSWER_FIXTURE_H_
