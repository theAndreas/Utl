// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Fuzzes from_chars() of a float against std::from_chars(), which it promises
 * to read as: a text it reads, the standard reads to the same end and the same
 * value; one it refuses as no number, the standard refuses too, but where the
 * standard reads `inf` or `nan`, which from_chars() leaves out; and one it
 * refuses as out of range, the standard does too, but where the text is long
 * enough for more than 4999 digits between its point and its first significant
 * one; both leave the value as it was, and both end where the standard does:
 * behind the number out of range, at the first char where none begins. It stops
 * at the first difference, which libFuzzer then reports with its input. One
 * difference is documented and not excepted, as no fuzzer is likely to find it:
 * a halfway point between two floats that only a digit behind the twentieth
 * significant one decides.
 */

#include <utl/charconv.h>
#include <utl/charconv_error.h>
#include <utl/status.h>

#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <system_error>

namespace {

// Whether [first, last) begins as `inf` or `nan` begin, behind a minus.
bool IsInfinityOrNan(char const* first, char const* last) {
  char const* letter{first};
  if ((letter != last) && (*letter == '-')) {
    ++letter;
  }
  if (letter == last) {
    return false;
  }
  return (*letter == 'i') || (*letter == 'I') || (*letter == 'n') ||
         (*letter == 'N');
}

bool SameFloat(float a, float b) {
  return (a == b) && (std::signbit(a) == std::signbit(b));
}

}  // namespace

// NOLINTNEXTLINE(readability-identifier-naming): libFuzzer's name
extern "C" int LLVMFuzzerTestOneInput(uint8_t const* data, size_t size) {
  // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): the input
  char const* const first{reinterpret_cast<char const*>(data)};
  char const* const last{first + size};
  float value{7.0F};
  float standard{7.0F};
  utl::from_chars_result const end{utl::from_chars(first, last, value)};
  std::from_chars_result const standard_end{
      std::from_chars(first, last, standard)};
  bool const read_otherwise{end.ec.IsOk() &&
                            ((standard_end.ec != std::errc{}) ||
                             (standard_end.ptr != end.ptr) ||
                             !SameFloat(value, standard))};
  bool const refused_otherwise{
      (end.ec == utl::CharconvError::kInvalidArgument) &&
      (((standard_end.ec != std::errc::invalid_argument) &&
        !IsInfinityOrNan(first, last)) ||
       (end.ptr != first))};
  constexpr size_t kShortestBeyond{5001};
  // Behind the number, as the standard ends one it reads or one out of range.
  bool const ended_otherwise{(standard_end.ec != std::errc::invalid_argument) &&
                             (standard_end.ptr != end.ptr)};
  bool const out_of_range_otherwise{
      (end.ec == utl::CharconvError::kOutOfRange) &&
      (!SameFloat(value, 7.0F) || ended_otherwise ||
       ((standard_end.ec != std::errc::result_out_of_range) &&
        (size < kShortestBeyond)))};
  if (read_otherwise || refused_otherwise || out_of_range_otherwise) {
    std::abort();  // NOLINT(bugprone-unsafe-functions): the fuzzer's report
  }
  return 0;
}
