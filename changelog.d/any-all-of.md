minor

`all_of()` and `any_of()`, whether every element of a range, or one of them, has a property, as
`std::all_of()` and `std::any_of()`, for a loop that returns at the first element it finds.

- **New:** `utl::all_of()` and `utl::any_of()` in `<utl/all_any_of.h>`, over two iterators and a
  function, lambda or object to call. `constexpr` where the build is C++14 or later; in a sketch
  of gnu++11 a plain function, as a `constexpr` loop needs C++14.
