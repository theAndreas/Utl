// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*!
 * \file
 * \brief The group an error comes from.
 */

#ifndef UTL_SRC_UTL_ERROR_GROUP_H_
#define UTL_SRC_UTL_ERROR_GROUP_H_

#include <Arduino.h>
#include <stddef.h>
#include <stdint.h>

#include "utl/internal/type_traits.h"

namespace utl {

/*!
 * \brief The group an error belongs to: the address of its name in flash.
 *
 * A value of 2 bytes that is copied and compared, and that takes no memory of
 * its own. Two groups are equal only if they are the same name, the same
 * array; two groups may share the words of their names.
 *
 * A group is its name; an enum class of its codes, which ends with `kCount`;
 * the ErrorTable of their entries; and beside the enum, in the same
 * namespace, a function `GetErrorTable()` that argument-dependent lookup
 * finds:
 *
 * \code{.cpp}
 * // font_error.h
 * enum class FontError : uint8_t { kUnknownChar, kNullText, kCount };
 * extern char const kFontErrorGroup[] PROGMEM;  // "font"
 * extern utl::ErrorTable<FontError> const kFontErrors PROGMEM;
 * constexpr utl::ErrorTable<FontError> const& GetErrorTable(FontError) {
 *   return kFontErrors;
 * }
 *
 * // font_error.cpp
 * char const kFontErrorGroup[] PROGMEM = "font";
 * utl::ErrorTable<FontError> const kFontErrors PROGMEM{kFontErrorGroup};
 * \endcode
 *
 * \warning Define the name and the table exactly once, in one `.cpp` file, and
 *          declare them `extern` in the header. A `const` defined in a header
 *          gets a copy in every file that includes it, each at an address of
 *          its own, and errors made in different files would not compare equal.
 *
 * The texts of the codes are not part of the group: a sketch that wants them
 * in words turns them on with UseMessages(), see messages.h.
 */
class ErrorGroup {
 public:
  /*!
   * \brief Makes the group whose name is `name`.
   *
   * \param[in] name The name, an array of chars in `PROGMEM`, defined once.
   */
  constexpr explicit ErrorGroup(char const* name) : name_{name} {}

  /*!
   * \brief Not of a null pointer: a group is named by an array of chars.
   */
  explicit ErrorGroup(decltype(nullptr)) = delete;

  /*! \brief Returns the name of the group, from flash. */
  __FlashStringHelper const* Name() const {
    // Chars in flash, as F() makes them.
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
    return reinterpret_cast<__FlashStringHelper const*>(name_);
  }

  /*!
   * \brief Returns whether `a` and `b` are the same group.
   *
   * \param[in] a A group.
   * \param[in] b Another group.
   */
  friend constexpr bool operator==(ErrorGroup a, ErrorGroup b) {
    return a.name_ == b.name_;
  }

  /*!
   * \brief Returns whether `a` and `b` are different groups.
   *
   * \param[in] a A group.
   * \param[in] b Another group.
   */
  friend constexpr bool operator!=(ErrorGroup a, ErrorGroup b) {
    return a.name_ != b.name_;
  }

 private:
  /*
   * The address of the name is what makes a group unique: no one has to hand
   * out group ids, and a component adds a group of its own without changing
   * this library. See docu/ErrorHandling.md of MaxMatrix, "Domains: what
   * makes one unique", for the alternatives that were weighed.
   *
   * A virtual Message(), as before, linked every text of every group into any
   * sketch that made an error, printed or not, as GCC cannot drop a virtual
   * function no one calls; and it put a vtable into RAM, which only a compiler
   * plugin moved to flash. A group object, as after that, still took 2 bytes
   * of RAM, as avr-gcc keeps const data there; the name lies in flash already.
   */
  char const* name_;
};

/*!
 * \brief One code of a group, as it lies in flash: an Error is its address.
 *
 * A group's ErrorTable holds one per code. An entry of its own, outside a
 * table, makes an Error of a code the enum does not name; it is another error
 * than the table's entry of the same group and code, as an Error is its
 * entry.
 *
 * 3 bytes of flash on the Uno, 8 on a 32-bit target, where the pointer is
 * aligned to 4.
 */
struct ErrorEntry {
  /*! \brief The name of the group, an array of chars in `PROGMEM`. */
  char const* group_name;
  /*! \brief The code within the group. */
  uint8_t code;
};

/*! \cond */
namespace internal {

/*
 * The entry of no error, which only the Error of an ok Status holds, so that a
 * Status needs no flag beside it. A function, not a constant: the static
 * analyzer of clang-tidy follows it, and so knows that a Result of an error is
 * not ok.
 */
constexpr ErrorEntry const* NoEntry() { return nullptr; }

}  // namespace internal
/*! \endcond */

/*!
 * \brief The entries of all codes of a group, made when compiled.
 *
 * Defined once, in `PROGMEM`, in the group's `.cpp`, and returned by the
 * group's `GetErrorTable()`, which argument-dependent lookup finds; see Error.
 * The enum of the codes ends with `kCount`, which is no code but their number:
 * so the table always has an entry for each code, even one added later, and
 * one for `kCount`, so that an Error of it reads nothing beyond the table.
 *
 * A table takes an entry per code and one more, in flash: 3 bytes each on
 * the Uno, 8 on a 32-bit target. No RAM.
 *
 * \tparam Code The enum class of the codes, of `uint8_t`, numbered from 0 up to
 *              `kCount`; checked when compiled.
 */
template <typename Code>
class ErrorTable {
 public:
  static_assert(sizeof(Code) == 1,
                "ErrorTable: the codes are an enum of uint8_t");

  /*! \brief The number of codes, `Code::kCount`. */
  static constexpr size_t kSize{static_cast<size_t>(Code::kCount)};

  static_assert(kSize > 0, "ErrorTable: a group has at least one code");

  /*!
   * \brief Makes an entry for each code and for `kCount`, all with the name
   *        `name`.
   *
   * \param[in] name The name of the group, an array of chars in `PROGMEM`.
   */
  constexpr explicit ErrorTable(char const* name) noexcept
      : ErrorTable{name, internal::MakeIndexSequence<kSize + 1>{}} {}

  /*! \brief Not of a null pointer: a group is named by an array of chars. */
  explicit ErrorTable(decltype(nullptr)) = delete;

  /*!
   * \brief Returns the entry of `code`.
   *
   * \param[in] code A code, or `kCount`. A value beyond `kCount`, as one cast
   *                 from a byte read from a device, gets the entry of `kCount`:
   *                 an Error of it prints as `kCount`, not as the value.
   */
  constexpr ErrorEntry const* entry(Code code) const& {
    return &entries_[Index(code)];
  }

  /*! \brief Deleted: of a temporary table, the entry would dangle. */
  ErrorEntry const* entry(Code code) const&& = delete;

 private:
  template <size_t... Codes>
  constexpr ErrorTable(char const* name,
                       internal::IndexSequence<Codes...>) noexcept
      : entries_{ErrorEntry{name, static_cast<uint8_t>(Codes)}...} {}

  /*
   * The index of the entry of `code`, kSize for kCount and beyond: an Error
   * of a code cast from a number reads nothing beyond the table. A constant
   * code, as nearly every one is, folds. A check of the code with
   * UTL_CHECK_ACCESS, tried before, cost SelfCheck 2560 bytes of flash, as
   * its report changed what GCC inlined.
   */
  static constexpr size_t Index(Code code) {
    return (static_cast<size_t>(code) < kSize) ? static_cast<size_t>(code)
                                               : kSize;
  }

  // Not utl::array, T-20: its at() returns a Result, which includes this
  // header, so the include would be a cycle.
  // One more than the codes, for kCount and any value beyond.
  // NOLINTNEXTLINE(modernize-avoid-c-arrays): T-20, see above
  ErrorEntry entries_[kSize + 1];
};

}  // namespace utl

#endif  // UTL_SRC_UTL_ERROR_GROUP_H_
