minor

A `CommandAnswer` can be made of a function, which takes each char of the answer, so that an
answer calls no virtual function of its own: a firmware on the AVR, whose port has none, adds no
vtable to its RAM for it.

- **An answer made of a function:** `utl::CommandAnswer answer{Put}` writes each char of the line
  through `Put`, its end of CR LF among them, and its numbers by `to_chars()`. One made of a
  `Print`, as `Serial`, answers as before, through its `write()`.
