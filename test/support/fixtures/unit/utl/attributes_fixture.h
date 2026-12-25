// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the tests of test/unit/utl/attributes_test.cpp share.

#ifndef UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_ATTRIBUTES_FIXTURE_H_
#define UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_ATTRIBUTES_FIXTURE_H_

#include <utl/attributes.h>

namespace utl_test {

// A result that must not be dropped, and an effect that shows the call.
class Sender {
 public:
  UTL_NODISCARD bool Send() {
    sent_ = true;
    return true;
  }

  UTL_NODISCARD bool sent() const { return sent_; }

 private:
  bool sent_{false};
};

}  // namespace utl_test

#endif  // UTL_TEST_SUPPORT_FIXTURES_UNIT_UTL_ATTRIBUTES_FIXTURE_H_
