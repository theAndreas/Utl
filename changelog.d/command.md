minor

Commands over `Serial`: a line of a number and options, ended by LF or CR LF and read as it
comes, its options by a table in flash, and answered in one line, as the Wordclock firmware does.

- **Commands:** `CommandReader` reads a line from a `Stream` without waiting, `ReadCommand()`
  finds its number and options, `ReadOptions()` reads the options, a `uint8_t`, a `uint16_t` or
  a text, by a table of `Option`s in flash and hands each to a `function_ref`, and
  `CommandAnswer` prints the answer, `9 A=3`, with the errors of `CommandError` and a sketch's
  own, `Error=4:A`. `examples/Commands` shows two commands.
