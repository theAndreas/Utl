# Checked access

What the standard leaves undefined, or what gives a placeholder here, can be reported before it
happens, for finding a mistake while a sketch is written, as the DET of AUTOSAR Classic does:
`value()` of a `Result` with an error, `*` and `->` of an empty `optional`, `[]` and
`flash_span::Read()` beyond the end, `[]`, `set()` and `reset()` of a `bitset` beyond N,
`front()` or `back()` of an empty `span`, `flash_span`, `string_view` or `inplace_vector`,
`pop_back()` of an empty `inplace_vector`, `erase()` beyond its end and one made of more elements
than it holds, which then each do nothing or keep what fits, and `remove_prefix()` or
`remove_suffix()` of more than there is, which then leaves an empty view, a `function_ref` made of a
null function pointer, or of a member function and a null pointer to its object, and a call of an
empty `inplace_function`, which returns `R()`. With `UTL_CHECK_ACCESS` at 1, set for the whole build
as `config.h` says, each goes to `utl::ReportMisuse()` first, which prints `utl: [] beyond the end`
on `Serial`:

```cpp
// A report of your own, in a .cpp of the sketch, replaces the default.
namespace utl {
void ReportMisuse(Misuse) {
  digitalWrite(LED_BUILTIN, HIGH);  // stays lit: something was misused
}
}  // namespace utl
```

At 0, the default, nothing of it is compiled: every example is the same to the byte as without
it. The default report lies in a file of its own and the library is linked as an archive
(`dot_a_linkage`), as in MaxMatrix: a sketch with a report of its own pulls in no `Serial`, 13
bytes of RAM against 190 with the default. A report of your own belongs in a `.cpp` of the
sketch, not the `.ino`, for which arduino-cli writes prototypes outside the namespace.
