// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Names the test of a case of a table by the case's name (testing.md TS-14).

#ifndef UTL_TEST_SUPPORT_CASE_NAME_H_
#define UTL_TEST_SUPPORT_CASE_NAME_H_

#include <gtest/gtest.h>

#include <string>

namespace utl_test {

// The name of the test of a case: the case's `name`.
struct CaseName {
  template <typename Case>
  std::string operator()(::testing::TestParamInfo<Case> const& info) const {
    return info.param.name;
  }
};

}  // namespace utl_test

#endif  // UTL_TEST_SUPPORT_CASE_NAME_H_
