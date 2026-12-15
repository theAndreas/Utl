// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// CommandReader: a line of a command, read from a Stream up to its end.

#include <gtest/gtest.h>
#include <utl/command/command_reader.h>
#include <utl/string_view.h>

#include <string>

#include "test/support/string_stream.h"

namespace utl_test {
namespace {

using utl::CommandReader;
using utl::string_view;

std::string Text(string_view view) {
  return std::string(view.data(), view.size());
}

TEST(CommandReaderTest, HoldsNoLineAtFirst) {
  CommandReader<8> const reader;

  EXPECT_EQ(Text(reader.line()), "");
  EXPECT_FALSE(reader.IsTooLong());
}

TEST(CommandReaderTest, ReadsALineUpToItsEnd) {
  StringStream in{"9 -A3\n"};
  CommandReader<8> reader;

  bool const read{reader.Read(in)};

  EXPECT_TRUE(read);
  EXPECT_EQ(Text(reader.line()), "9 -A3");
}

TEST(CommandReaderTest, WaitsForTheEndOfALine) {
  StringStream in{"9 -A"};
  CommandReader<8> reader;

  bool const read{reader.Read(in)};

  EXPECT_FALSE(read);
}

TEST(CommandReaderTest, HoldsTheLineReadSoFar) {
  StringStream in{"9 -A"};
  CommandReader<8> reader;

  EXPECT_FALSE(reader.Read(in));

  EXPECT_EQ(Text(reader.line()), "9 -A");
}

TEST(CommandReaderTest, SaysALineIsTooLongBeforeItsEnd) {
  StringStream in{"9 -A3 -M1"};
  CommandReader<4> reader;

  EXPECT_FALSE(reader.Read(in));

  EXPECT_TRUE(reader.IsTooLong());
  EXPECT_EQ(Text(reader.line()), "9 -A");
}

TEST(CommandReaderTest, GoesOnWithALineThatCameInParts) {
  StringStream in{"9 -A"};
  CommandReader<8> reader;
  EXPECT_FALSE(reader.Read(in));
  in.Append("3\n");

  bool const read{reader.Read(in)};

  EXPECT_TRUE(read);
  EXPECT_EQ(Text(reader.line()), "9 -A3");
}

TEST(CommandReaderTest, ReadsNoFurtherThanTheEndOfALine) {
  StringStream in{"1\n2\n"};
  CommandReader<8> reader;

  EXPECT_TRUE(reader.Read(in));

  EXPECT_EQ(Text(reader.line()), "1");
  EXPECT_EQ(in.available(), 2);
}

TEST(CommandReaderTest, StartsTheNextLineAfterOneWasRead) {
  StringStream in{"12\n3\n"};
  CommandReader<8> reader;
  EXPECT_TRUE(reader.Read(in));

  bool const read{reader.Read(in)};

  EXPECT_TRUE(read);
  EXPECT_EQ(Text(reader.line()), "3");
}

TEST(CommandReaderTest, ReadsAnEmptyLine) {
  StringStream in{"\n"};
  CommandReader<8> reader;

  bool const read{reader.Read(in)};

  EXPECT_TRUE(read);
  EXPECT_EQ(Text(reader.line()), "");
}

TEST(CommandReaderTest, KeepsALineAsLongAsItsSize) {
  StringStream in{"12345678\n"};
  CommandReader<8> reader;

  EXPECT_TRUE(reader.Read(in));

  EXPECT_EQ(Text(reader.line()), "12345678");
  EXPECT_FALSE(reader.IsTooLong());
}

TEST(CommandReaderTest, CutsALineLongerThanItsSize) {
  StringStream in{"123456789\n"};
  CommandReader<8> reader;

  EXPECT_TRUE(reader.Read(in));

  EXPECT_EQ(Text(reader.line()), "12345678");
  EXPECT_TRUE(reader.IsTooLong());
}

TEST(CommandReaderTest, ReadsTheLineAfterOneTooLongAsAnyOther) {
  StringStream in{"123456789\n1\n"};
  CommandReader<8> reader;
  EXPECT_TRUE(reader.Read(in));

  EXPECT_TRUE(reader.Read(in));

  EXPECT_EQ(Text(reader.line()), "1");
  EXPECT_FALSE(reader.IsTooLong());
}

TEST(CommandReaderTest, DropsACarriageReturnBeforeTheEnd) {
  StringStream in{"9 -A3\r\n"};
  CommandReader<8> reader;

  EXPECT_TRUE(reader.Read(in));

  EXPECT_EQ(Text(reader.line()), "9 -A3");
}

TEST(CommandReaderTest, DropsACarriageReturnThatCameApartFromTheEnd) {
  StringStream in{"9 -A3\r"};
  CommandReader<8> reader;
  EXPECT_FALSE(reader.Read(in));
  in.Append("\n");

  bool const read{reader.Read(in)};

  EXPECT_TRUE(read);
  EXPECT_EQ(Text(reader.line()), "9 -A3");
}

TEST(CommandReaderTest, KeepsACarriageReturnWithinALine) {
  StringStream in{"1\r2\n"};
  CommandReader<8> reader;

  EXPECT_TRUE(reader.Read(in));

  EXPECT_EQ(Text(reader.line()), "1\r2");
}

TEST(CommandReaderTest, KeepsACarriageReturnThatCameApartFromWhatFollows) {
  StringStream in{"1\r"};
  CommandReader<8> reader;
  EXPECT_FALSE(reader.Read(in));
  in.Append("2\n");

  EXPECT_TRUE(reader.Read(in));

  EXPECT_EQ(Text(reader.line()), "1\r2");
}

TEST(CommandReaderTest, CutsALineWhoseCarriageReturnFindsItFull) {
  StringStream in{"9 -A3\rX\n"};
  CommandReader<5> reader;

  EXPECT_TRUE(reader.Read(in));

  EXPECT_EQ(Text(reader.line()), "9 -A3");
  EXPECT_TRUE(reader.IsTooLong());
}

TEST(CommandReaderTest, DropsOnlyTheLastOfTwoCarriageReturns) {
  StringStream in{"1\r\r\n"};
  CommandReader<8> reader;

  EXPECT_TRUE(reader.Read(in));

  EXPECT_EQ(Text(reader.line()), "1\r");
}

TEST(CommandReaderTest, KeepsALineAsLongAsItsSizeBeforeACarriageReturn) {
  StringStream in{"9 -A3\r\n"};
  CommandReader<5> reader;

  EXPECT_TRUE(reader.Read(in));

  EXPECT_EQ(Text(reader.line()), "9 -A3");
  EXPECT_FALSE(reader.IsTooLong());
}

TEST(CommandReaderTest, KeepsAByteAbove127) {
  StringStream in{"T\xB0\n"};
  CommandReader<8> reader;

  EXPECT_TRUE(reader.Read(in));

  EXPECT_EQ(Text(reader.line()), "T\xB0");
}

}  // namespace
}  // namespace utl_test
