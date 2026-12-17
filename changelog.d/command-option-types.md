minor

An option of a command takes further types, each behind a switch of `config.h` that is 0 by
default, so that a sketch pays only for those it reads.

- **More types of an option:** a char, the signed integers of 8 to 64 bits, `uint32_t`,
  `uint64_t` and a float, with `UTL_COMMAND_OPTION_CHAR`, `_INT8`, `_INT16`, `_INT32`, `_INT64`,
  `_UINT32`, `_UINT64` and `_FLOAT` at 1. A signed number or a float takes a minus right behind
  the name, `-T-40`; a minus with no digit behind it still starts the next option. A table that
  names a type whose switch is 0 does not compile.
