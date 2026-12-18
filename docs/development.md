# Development

## Build and check

Needs `arduino-cli`, a host `g++` and `clang`, `simavr`, `uv` and `jq`; for the tests on the
host CMake, Ninja and GoogleTest (`libgtest-dev`), and for the target `cmake` avr-gcc and
avr-libc from apt (`gcc-avr`, `avr-libc`); for the reference Doxygen. The dev container
below has them all. `make` lists every build and check:

```bash
make setup          # arduino:avr 1.8.8, and a plugin for each avr-gcc in build/
make lint           # clang-format, cpplint, shellcheck, actionlint, ruff; make fmt formats
make tests          # the tests on the host, by GCC, in both variants
make clang          # the same by clang
make sanitize       # the same under AddressSanitizer and UBSan
make coverage       # the same with --coverage: what of src/ they reach
make tidy           # clang-tidy: library and examples as for the Uno, and the tests
make headers        # every header compiled on its own, for the host and for the Uno
make self-check     # examples/SelfCheck in simavr, for each target in each variant
make examples       # every example for each target in each variant, fails on a warning
make stack          # the deepest stack of each example of the target cmake
make docs           # the reference from the Doxygen blocks, in build/docs/html
make keypad         # examples/Keypad in simavr with keys pressed, ~40 s a variant
make check          # all of it but keypad, warnings as errors, as CI
```

The checks, CI and the dev container come from the template
[embedded-cpp-template](https://github.com/theAndreas/embedded-cpp-template), and `uv run
copier update` brings its newest version. What is Utl's own for them lies in `tools/project.sh`:
the two targets, the board, the pinned core, the three variants and their flags, the plugins,
and the check that the flash variant leaves no vtable in RAM; in `tools/stack.toml`, the rules of
`make stack`, and in `tools/stack_cuts.txt` what they cut; and in `tools/project.mk`, the target `keypad`.

The dev container in `.devcontainer/` carries all of it, with clangd for IntelliSense, which
`.clangd` points at the compilation databases of CMake and of `tools/tidy.sh`; see
[its README](../.devcontainer/README.md).

The tests on the host (`test/`) run the library against a mock of the Arduino core
(`test/mock/`), built as gnu++11 as avr-gcc builds it, as built by default and with misuse
checked, as `SelfCheck` is. They reach every line and every branch of `src/`; gcov counts a
template per instance, so the report merges them per line. What they cannot see is the AVR itself:
the host has no separate flash, so a text in flash read as one in RAM passes there. That, and the
core's vtables in flash, is what `SelfCheck` in simavr is for.

What must not compile has tests too. Each file in `test/compile_fail/` uses utl wrongly, an
`Inspect()` whose function returns a value, say, and names in a line `// Expected: ...` the
message of the `static_assert` that has to stop it. CMake makes a test of each, which calls the
compiler on the file and passes only if that message comes; a `static_assert` that went missing
fails it. A new case is a new file there, nothing else.

CI runs the same targets on every pull request: the builds and tests in
`.github/workflows/ci.yml`, the analysers in `.github/workflows/static-analysis.yml`; the table
of flash and RAM lands in the summary of the job "Examples". `make keypad` runs apart, in
`.github/workflows/keypad.yml`, for a pull request that changes the sketch or what of the library
it uses, and by hand ("Run workflow"), as simavr takes about 40 s a variant for its 0.3 s of keys.

The reference, built from the Doxygen blocks of `src/`, is published at
<https://theandreas.github.io/Utl/>; how a block is written, and how it is checked, is in
[docs/documentation.md](documentation.md). `tools/docs.sh` builds it and fails on a block
Doxygen cannot read or an entity of the API without one; CI runs it on every pull request
(`.github/workflows/docs.yml`) and publishes it from `main`.

The code follows the [Google C++ Style Guide](https://google.github.io/styleguide/cppguide.html),
the scripts the [Shell Style Guide](https://google.github.io/styleguide/shellguide.html).
Three exceptions are forced by Arduino: sources end in `.cpp`, as `arduino-cli` compiles no
`.cc`, and so do the tests on the host, which it never sees, so that one ending holds throughout;
the header `Utl.h` is named after the library, as Arduino expects; and a sketch
includes its own headers without a directory (see `examples/CPPLINT.cfg`). One is chosen:
`const` stands right of what it qualifies, `char const*` and `Status const&`, as in MaxMatrix.
The guide prefers it on the left but does not require it; `.clang-format` moves it, and
`tools/lint.sh` fails on one on the left.

`tools/lint.sh` and `tools/tidy.sh` fetch their tools from PyPI through `uvx`, at fixed versions, so
that nothing has to be installed. `.clang-tidy` turns on broad groups of checks and turns off, each
with its reason, what contradicts the Google style or cannot be had on the AVR. It also checks Google's names
with `readability-identifier-naming`, a private member ending in `_`, a parameter in `snake_case`,
a constant with `k`, apart from what mimics the standard library and the accessors, which Google
names like variables: clang-format cannot rename, and cpplint does not look at names.

Nothing has run on a board yet; `SelfCheck` should print the same there as in simavr.

## The deepest stack

`make stack` adds up the deepest stack of each example of the target `cmake`, from the call
graphs avr-gcc 14 writes, as avr-gcc 7.3 of the core cannot, and fails where it does not fit the
RAM that `.data` and `.bss` leave: the template's `tools/lib/stack/avr_stack.py`, its interrupts
included. A call through a pointer, as a virtual function of the core's `Print`, a
`function_ref` or an `inplace_function` makes, is taken to reach every function whose address
the program takes. Where that would be a recursion that cannot happen, a rule of
`tools/stack.toml` says what such a call never reaches, each with its reason; they are facts of
these examples, not of every sketch. `tools/stack_cuts.txt` lists the calls each rule cuts, and
`make stack` fails where they change, so that a changed example has the reasons read again.
`SelfCheck` takes 228 bytes at most in `checked`, of 1622
free; what it measures at run time, the paths its checks take, stays below.
