minor

`Clamp()` keeps a value within two bounds, and three more of the standard's traits let a template
say in words what it asks of its types.

- **`Clamp()`:** `utl::Clamp(value, least, most)`, `std::clamp()` of C++17, named and returning a
  copy as `Min()` and `Max()` do.
- **Traits:** `is_same`, `is_default_constructible` and `conjunction` in `<utl/type_traits.h>`,
  each with the member `value`, as `is_base_of`.
