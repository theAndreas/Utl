// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the tests of test/unit/utl/command/read_options_test.cpp share.

#ifndef UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_COMMAND_READ_OPTIONS_FIXTURE_H_
#define UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_COMMAND_READ_OPTIONS_FIXTURE_H_

#include <avr/pgmspace.h>
#include <gtest/gtest.h>
#include <utl/array.h>
#include <utl/command/command_answer.h>
#include <utl/command/option.h>
#include <utl/command/read_options.h>
#include <utl/config.h>  // IWYU pragma: keep
#include <utl/flash_span.h>
#include <utl/string_view.h>

#include <cstdint>
#include <sstream>
#include <string>
#include <vector>

#include "test/support/case_name.h"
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
#if UTL_COMMAND_OPTION_CHAR
  if (char const* const value{argument.value.get_if<char>()}) {
    return name + "char:" + *value;
  }
#endif
#if UTL_COMMAND_OPTION_INT8
  if (int8_t const* const value{argument.value.get_if<int8_t>()}) {
    return name + "i8:" + std::to_string(*value);
  }
#endif
#if UTL_COMMAND_OPTION_INT16
  if (int16_t const* const value{argument.value.get_if<int16_t>()}) {
    return name + "i16:" + std::to_string(*value);
  }
#endif
#if UTL_COMMAND_OPTION_INT32
  if (int32_t const* const value{argument.value.get_if<int32_t>()}) {
    return name + "i32:" + std::to_string(*value);
  }
#endif
#if UTL_COMMAND_OPTION_INT64
  if (int64_t const* const value{argument.value.get_if<int64_t>()}) {
    return name + "i64:" + std::to_string(*value);
  }
#endif
#if UTL_COMMAND_OPTION_UINT32
  if (uint32_t const* const value{argument.value.get_if<uint32_t>()}) {
    return name + "u32:" + std::to_string(*value);
  }
#endif
#if UTL_COMMAND_OPTION_UINT64
  if (uint64_t const* const value{argument.value.get_if<uint64_t>()}) {
    return name + "u64:" + std::to_string(*value);
  }
#endif
#if UTL_COMMAND_OPTION_FLOAT
  if (float const* const value{argument.value.get_if<float>()}) {
    // The shortest of 6 digits, "2.5" rather than to_string()'s "2.500000".
    std::ostringstream out;
    out << name << "float:" << *value;
    return out.str();
  }
#endif
  utl::string_view const text{*argument.value.get_if<utl::string_view>()};
  return name + "text:" + std::string(text.data(), text.size());
}

/*
 * What ReadOptions() makes of `options`: the options it hands on, and what
 * it answers. Named apart from the Read of the charconv tests, as the
 * fixtures of all tests share one program.
 */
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

// What ReadOptions() makes of `options` by a table of the option N of `Type`
// and the option A of a uint8_t, which shows where the reading goes on.
template <utl::OptionType Type>
OptionsRead ReadOfType(utl::string_view options) {
  static constexpr utl::array<utl::Option, 2> kTable PROGMEM{
      {{'N', Type}, {'A', utl::OptionType::kUint8}}};
  OptionsRead read;
  StringPrint out;
  utl::CommandAnswer answer{out};
  auto record{[&read](utl::OptionArgument const& argument) {
    read.handed.push_back(Describe(argument));
  }};

  utl::ReadOptions(options, utl::flash_span<utl::Option>{kTable}, record,
                   answer);

  read.answer = out.text;
  return read;
}

// A case of an option of a type behind a switch: the line of options, how it
// is read, and what is handed on and answered.
struct SwitchedTypeCase {
  char const* name;
  OptionsRead (*read)(utl::string_view options);
  char const* options;
  char const* handed;
  char const* answer;
};

class ReadOptionsOfSwitchedTypeTest
    : public ::testing::TestWithParam<SwitchedTypeCase> {};

}  // namespace utl_test

#endif  // UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_COMMAND_READ_OPTIONS_FIXTURE_H_
