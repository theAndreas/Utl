// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * The command module: its table of options lies in PROGMEM only, so a read
 * from RAM at its address finds other options, and its answer prints its
 * texts from flash. What it reads and answers the host tests.
 */

#include <Print.h>
#include <Utl.h>
#include <avr/pgmspace.h>
#include <stddef.h>
#include <stdint.h>

#include "self_check.h"

namespace self_check {
namespace {

constexpr utl::array<utl::Option, 2> kOptions PROGMEM{
    {{'A', utl::OptionType::kUint8}, {'S', utl::OptionType::kUint16}}};

// Keeps what is printed to it, as far as it has room. Final, as the core's
// Print has no virtual destructor (C-7).
class Recorder final : public Print {
 public:
  size_t write(uint8_t byte) override {
    return text_.push_back(static_cast<char>(byte)).IsOk() ? 1u : 0u;
  }

  utl::string_view text() const& {
    return utl::string_view{text_.data(), text_.size()};
  }
  utl::string_view text() const&& = delete;

 private:
  utl::inplace_vector<char, 24> text_;
};

}  // namespace

void CheckCommand() {
  Recorder recorder;
  utl::CommandAnswer answer{recorder};
  uint16_t sum{0};
  utl::Command const command{utl::ReadCommand("9 -A3 -S2000 -X1", 9)};
  answer.PrintCommand(command.number);
  utl::ReadOptions(
      command.options, utl::flash_span<utl::Option>{kOptions},
      [&sum](utl::OptionArgument const& option) {
        uint8_t const* const small{option.value.get_if<uint8_t>()};
        uint16_t const* const large{option.value.get_if<uint16_t>()};
        sum += (small != nullptr) ? *small : *large;
      },
      answer);
  Check(sum == 2003u, F("ReadOptions reads its table from flash"));
  Check(recorder.text() == utl::string_view{"9 Error=3:X"},
        F("CommandAnswer prints its texts from flash"));
}

}  // namespace self_check
