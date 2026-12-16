// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the tests of test/unit/utl/command/read_options_test.cpp share.

#ifndef UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_COMMAND_READ_OPTIONS_FIXTURE_H_
#define UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_COMMAND_READ_OPTIONS_FIXTURE_H_

#include <avr/pgmspace.h>
#include <utl/array.h>
#include <utl/command/command_answer.h>
#include <utl/command/option.h>
#include <utl/command/read_options.h>
#include <utl/flash_span.h>
#include <utl/string_view.h>

#include <cstdint>
#include <string>
#include <vector>

#include "test/support/string_print.h"

namespace utl_test {

using utl::Option;
using utl::OptionArgument;
using utl::OptionType;

using Handed = std::vector<std::string>;

inline constexpr utl::array<utl::Option, 4> kOptions PROGMEM{
    {{'A', utl::OptionType::kUint8},
     {'M', utl::OptionType::kUint8},
     {'S', utl::OptionType::kUint16},
     {'T', utl::OptionType::kText}}};

// An option as it was handed on: its name, the type of its argument and the
// argument, as "A=u8:3".
inline std::string Describe(utl::OptionArgument const& argument) {
  std::string const name{argument.name, '='};
  if (uint8_t const* const value{argument.value.get_if<uint8_t>()}) {
    return name + "u8:" + std::to_string(*value);
  }
  if (uint16_t const* const value{argument.value.get_if<uint16_t>()}) {
    return name + "u16:" + std::to_string(*value);
  }
  utl::string_view const text{*argument.value.get_if<utl::string_view>()};
  return name + "text:" + std::string(text.data(), text.size());
}

// What ReadOptions() makes of `options`: the options it hands on, and what
// it answers. Named apart from the Read of the charconv tests, as the
// fixtures of all tests share one program.
struct OptionsRead {
  std::vector<std::string> handed;
  std::string answer;
};

inline OptionsRead ReadFrom(utl::string_view options) {
  OptionsRead read;
  StringPrint out;
  utl::CommandAnswer answer{out};
  auto record{[&read](utl::OptionArgument const& argument) {
    read.handed.push_back(Describe(argument));
  }};

  utl::ReadOptions(options, utl::flash_span<utl::Option>{kOptions}, record,
                   answer);

  read.answer = out.text;
  return read;
}

// A table with a type OptionType does not name, as a table in flash may
// hold one.
inline constexpr utl::array<Option, 2> kUnnamedType PROGMEM{
    {{'U', static_cast<OptionType>(7)}, {'A', OptionType::kUint8}}};

}  // namespace utl_test

#endif  // UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_COMMAND_READ_OPTIONS_FIXTURE_H_
