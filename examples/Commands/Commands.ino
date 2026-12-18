// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Commands over Serial, at 115200 baud, one a line: its number, then its
 * options; a line ends with LF or CR LF, as the Serial Monitor may send.
 * Command 1 blinks the LED on pin 13, command 2 names the board; each answers
 * with what it holds now.
 *
 *   1 -O1 -P250     blinks every 250 ms          1 O=1 P=250
 *   1 -O0           stops blinking               1 O=0 P=250
 *   2 -NKitchen     names the board              2 N=Kitchen
 *   2 -NA much too long name                     2 Error=6:N N=Kitchen
 *   1 -P70000       out of range, kept           1 Error=4:P O=0 P=250
 *   7               no such command              Error=2
 */

#include <Utl.h>
#include <avr/pgmspace.h>
#include <stddef.h>
#include <stdint.h>

namespace {

constexpr uint8_t kBlinkCommand{1};
constexpr uint8_t kNameCommand{2};
constexpr uint8_t kLastCommand{kNameCommand};

// The error of a name longer than the board keeps: the sketch's own code.
constexpr uint8_t kNameTooLong{utl::kFirstOwnCommandError};

// The options of each command: in flash, not RAM.
constexpr utl::array<utl::Option, 2> kBlinkOptions PROGMEM{
    {{'O', utl::OptionType::kUint8}, {'P', utl::OptionType::kUint16}}};
constexpr utl::array<utl::Option, 1> kNameOptions PROGMEM{
    {{'N', utl::OptionType::kText}}};

utl::CommandReader<40> reader;

bool blinking{false};
uint16_t period{500};
uint32_t last_toggle{0};
constexpr size_t kNameLength{12};
utl::inplace_vector<char, kNameLength> name;

void HandleBlink(utl::string_view options, utl::CommandAnswer& answer) {
  utl::ReadOptions(
      options, utl::flash_span<utl::Option>{kBlinkOptions},
      [](utl::OptionArgument const& option) {
        if (option.name == 'O') {
          blinking = (*option.value.get_if<uint8_t>() != 0);
        } else {
          period = *option.value.get_if<uint16_t>();
        }
      },
      answer);
  if (!blinking) {
    digitalWrite(LED_BUILTIN, LOW);
  }
  answer.PrintField('O', blinking ? 1u : 0u);
  answer.PrintField('P', period);
}

void HandleName(utl::string_view options, utl::CommandAnswer& answer) {
  utl::ReadOptions(
      options, utl::flash_span<utl::Option>{kNameOptions},
      [&answer](utl::OptionArgument const& option) {
        utl::string_view const text{*option.value.get_if<utl::string_view>()};
        if (text.size() > kNameLength) {
          answer.PrintError(kNameTooLong, 'N');
          return;
        }
        name.clear();
        for (char const letter : text) {
          name.push_back(letter);  // There is room: the size is checked above
        }
      },
      answer);
  answer.PrintField('N', utl::string_view{name.data(), name.size()});
}

void Handle(utl::string_view line) {
  utl::CommandAnswer answer{Serial};
  if (reader.IsTooLong()) {
    answer.PrintError(utl::CommandError::kLineTooLong);
    answer.End();
    return;
  }
  utl::Command const command{utl::ReadCommand(line, kLastCommand)};
  switch (command.number) {
    case kBlinkCommand:
      answer.PrintCommand(command.number);
      HandleBlink(command.options, answer);
      break;
    case kNameCommand:
      answer.PrintCommand(command.number);
      HandleName(command.options, answer);
      break;
    default:
      answer.PrintError(utl::CommandError::kUnknownCommand);
      break;
  }
  answer.End();
}

}  // namespace

void setup() {
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);
}

void loop() {
  if (reader.Read(Serial)) {
    Handle(reader.line());
  }
  uint32_t const now{millis()};
  if (blinking && ((now - last_toggle) >= period)) {
    last_toggle = now;
    digitalWrite(LED_BUILTIN, (digitalRead(LED_BUILTIN) == HIGH) ? LOW : HIGH);
  }
}
