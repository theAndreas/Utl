minor

`flash_span` reads an element into an object the caller already has.

- **New:** `flash_span::Read(index, value)`, unchecked and [checked](README.md#checked-access) as
  `[]`, and `flash_span::at(index, value)`, which returns a `Status` and leaves the object as it was
  beyond the end. For an element larger than a few bytes, a glyph of a font, they save the copy a
  returned element costs, some hundreds of bytes of flash on the AVR for the glyphs of a few fonts.
