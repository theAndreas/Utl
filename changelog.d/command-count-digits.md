patch

ReadOptions() counts the digits behind a minus of an unsigned option itself, rather than by
from_chars(), which takes less flash.

- **Commands:** the answers are the same. An image that reads options takes up to some 50 bytes
  less flash on the AVR: 86 in the SelfCheck example, none in Commands, 48 in a firmware with
  options of uint8_t and uint16_t.
