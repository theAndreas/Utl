patch

A member function given to `function_ref` with `UTL_CW()` compiles on the AVR where its
class is declared as a sketch declares one, outside an unnamed namespace.

- **`function_ref` of a member function:** the check that the function given as a constant is
  not null compared its address with `nullptr` when compiling. avr-gcc, on which address 0 is
  valid, and GCC under `-fsanitize=null` cannot tell that the address of a member function of
  external linkage is not null, and stopped the build. The check no longer compares the
  address, and a null constant still stops the build.
