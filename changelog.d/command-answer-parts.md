minor

A `CommandAnswer` prints what a firmware's answers hold beyond the options of a command: a field
of any integer, one with a name of its own, no error, and an error with the part it comes from.

- **Fields of any integer:** a field of an integer of any width, signed or not, as `T=-40`, where
  it took a `uint16_t` before; a `char` in the place of the value does not compile.
- **A field with a name of its own:** `PrintField(F("RpcId"), id)` prints `RpcId=22`, for a value
  that is of no option.
- **No error:** `CommandError::kNone`, code 0, prints `Error=0`, for a command that carries
  something out.
- **An error with its source:** `PrintError(utl::ErrorSource{F("Api"), 3}, code)` prints
  `Api=3:Error=6`, for a command that calls several parts and answers which one failed.
