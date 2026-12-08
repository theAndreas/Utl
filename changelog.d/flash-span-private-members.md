patch

`flash_span` reads an element of one, two or four bytes without a warning by GCC where the
element's class is not trivial or has private members.

- **Fixed:** an element of such a width whose class has a constructor of its own, or private
  members, made GCC's `-Wclass-memaccess` warn at the read, an error in a build with warnings as
  errors. Such a class is trivially copyable all the same, and is read as before.
