# Commands

```cpp
constexpr utl::array<utl::Option, 1> kBrightnessOptions PROGMEM{
    {{'B', utl::OptionType::kUint8}}};
utl::CommandReader<40> reader;

void loop() {
  if (reader.Read(Serial)) {  // "9 -B200" has come
    utl::CommandAnswer answer{Serial};
    utl::Command const command{utl::ReadCommand(reader.line(), 9)};
    if (command.number == 9) {
      answer.PrintCommand(9);
      utl::ReadOptions(command.options, utl::flash_span<utl::Option>{kBrightnessOptions},
                       [](utl::OptionArgument const& option) {
                         brightness = *option.value.get_if<uint8_t>();
                       },
                       answer);
      answer.PrintField('B', brightness);
    } else {
      answer.PrintError(utl::CommandError::kUnknownCommand);
    }
    answer.End();  // "9 B=200"
  }
}
```

A line protocol for a sketch that is set up over `Serial` while it runs (`command/`): a line is
the number of a command, 1 to the last a sketch has, and its options, each a `-`, its name, a printed char as a
letter, and its argument right behind it, `-B200`; it ends with LF or CR LF, as the Serial Monitor
sends either. `CommandReader` reads a line from a `Stream` as its bytes come, without waiting,
into a buffer of the size it is given; a longer one is cut, and says so.
`ReadCommand()` finds the number and the options in it, and `ReadOptions()` reads the options by a
table of the command's, in flash: a `uint8_t`, a `uint16_t`, as `from_chars()` reads them, or a
text up to the next `-`, a `string_view` into the line. It hands each option to a `function_ref`
and answers each it cannot read itself, and the reading goes on behind it.

Further types are each behind a switch of `config.h`, all 0 by default: a char,
`UTL_COMMAND_OPTION_CHAR`, the signed integers of 8 to 64 bits, `UTL_COMMAND_OPTION_INT8` to
`_INT64`, `uint32_t` and `uint64_t`, `UTL_COMMAND_OPTION_UINT32` and `_UINT64`, and a float,
`UTL_COMMAND_OPTION_FLOAT`. A switch and not a template, as the reader finds the type of an option
in its table only while it runs: each type switched on is linked, whether a table names it or not,
and a sketch turns on only those it reads. On the Uno, `examples/Commands` grows by 74 bytes of
flash for the char, some 250 to 550 for an integer of 8 to 32 bits or a `uint64_t`, 974 for an
`int64_t` and 2434 for a float, which links the soft-float routines of avr-libc.

`CommandAnswer` prints the answer, one line of parts apart by a space: the command's number, the
errors of its options as they come, then a field for each value, `B=200`: a text, or an integer
of any width, `T=-40`, and for a value that is of no option a name of its own in flash,
`RpcId=22`. An error is `Error=<code>`, with `:<name>` of the option it is of: `CommandError`
names the protocol's, 1 a line too long, 2 no such command, 3 no such option, 4 a number out of
range and 5 an option without its number, and 0 for none, which a command that carries something
out answers with; a sketch's own start at `kFirstOwnCommandError`, 6. An error of a part the
command calls has that part in front, `Api=3:Error=6`. A program on the PC reads a field by its
name and an error by its code, and so needs no text from the board.

An answer made of `Serial`, or of any other `Print`, calls its `write()`. One made of a function,
`utl::CommandAnswer answer{Put}`, writes each char through that function and calls no virtual
function of its own: on the AVR, where a vtable lies in RAM, a firmware whose port has none adds
none for the answer.

The protocol is that of the [Wordclock](https://github.com/theAndreas/Wordclock) firmware, made
reusable. On the Uno, `examples/Commands` with two commands takes 4370 bytes of flash and 249 of
RAM, `Serial` included.
