// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// A Stream that gives the bytes of a text and then none, for the tests of what
// reads a Stream.

#ifndef UTL_TEST_SUPPORT_STRING_STREAM_H_
#define UTL_TEST_SUPPORT_STRING_STREAM_H_

#include <Arduino.h>
#include <stddef.h>
#include <stdint.h>

#include <string>
#include <utility>

namespace utl_test {

class StringStream : public Stream {
 public:
  explicit StringStream(std::string input) : input_{std::move(input)} {}

  int available() override {
    return static_cast<int>(input_.size() - position_);
  }
  int read() override {
    int const next{peek()};
    if (next >= 0) {
      ++position_;
    }
    return next;
  }
  int peek() override {
    if (position_ == input_.size()) {
      return -1;
    }
    return static_cast<unsigned char>(input_[position_]);
  }
  // Drops what is printed: the tests read from it only.
  size_t write(uint8_t /*c*/) override { return 1; }

  // Gives `more` behind what is left, as bytes that come later.
  void Append(std::string const& more) { input_ += more; }

 private:
  std::string input_;
  size_t position_{0};
};

}  // namespace utl_test

#endif  // UTL_TEST_SUPPORT_STRING_STREAM_H_
