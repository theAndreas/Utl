// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// CommandReader: a line of a command, read from a Stream up to its end.

#include <gtest/gtest.h>

#include <string>

#include "test/support/fixtures/unit/utl/command/command_reader_fixture.h"
#include "test/support/string_stream.h"

namespace utl_test {
namespace {

/*!
 * Test that a reader that has read nothing yet holds an empty line, which is
 * not too long.
 */
TEST(CommandReaderTest, HoldsNoLineAtFirst) {
  CommandReader<8> const reader;

  EXPECT_EQ(Text(reader.line()), "");
  EXPECT_FALSE(reader.IsTooLong());
}

/*!
 * Test that a whole line that is in the Stream at once is read, without its
 * LF.
 */
TEST(CommandReaderTest, ReadsALineUpToItsEnd) {
  StringStream in{"9 -A3\n"};
  CommandReader<8> reader;

  bool const read{reader.Read(in)};

  EXPECT_TRUE(read);
  EXPECT_EQ(Text(reader.line()), "9 -A3");
}

/*!
 * Test that a line that has not ended yet, as loop() finds it, is not read,
 * as loop() must not handle it.
 */
TEST(CommandReaderTest, WaitsForTheEndOfALine) {
  StringStream in{"9 -A"};
  CommandReader<8> reader;

  bool const read{reader.Read(in)};

  EXPECT_FALSE(read);
}

/*!
 * Test that line() holds what was read of a line while its end has not come
 * yet.
 */
TEST(CommandReaderTest, HoldsTheLineReadSoFar) {
  StringStream in{"9 -A"};
  CommandReader<8> reader;

  EXPECT_FALSE(reader.Read(in));

  EXPECT_EQ(Text(reader.line()), "9 -A");
}

/*!
 * Test that a line that outgrows the reader is too long before its end has
 * come, which a sketch can see at once.
 */
TEST(CommandReaderTest, SaysALineIsTooLongBeforeItsEnd) {
  StringStream in{"9 -A3 -M1"};
  CommandReader<4> reader;

  EXPECT_FALSE(reader.Read(in));

  EXPECT_TRUE(reader.IsTooLong());
  EXPECT_EQ(Text(reader.line()), "9 -A");
}

/*!
 * Test that a line that comes in two parts, as a slow serial line brings it,
 * is read whole.
 *
 * - the first part, without its end: no line yet
 * - the rest, with its end: the whole line, its parts joined
 */
TEST(CommandReaderTest, GoesOnWithALineThatCameInParts) {
  StringStream in{"9 -A"};
  CommandReader<8> reader;
  EXPECT_FALSE(reader.Read(in));
  in.Append("3\n");

  bool const read{reader.Read(in)};

  EXPECT_TRUE(read);
  EXPECT_EQ(Text(reader.line()), "9 -A3");
}

/*!
 * Test that of two lines in the Stream at once only the first is read, the
 * second left in it for the next call.
 */
TEST(CommandReaderTest, ReadsNoFurtherThanTheEndOfALine) {
  StringStream in{"1\n2\n"};
  CommandReader<8> reader;

  EXPECT_TRUE(reader.Read(in));

  EXPECT_EQ(Text(reader.line()), "1");
  EXPECT_EQ(in.available(), 2);
}

/*!
 * Test that a line shorter than the one before it holds nothing of that one.
 *
 * - a line of two chars, read
 * - the next, of one, holds none of the one before
 */
TEST(CommandReaderTest, StartsTheNextLineAfterOneWasRead) {
  StringStream in{"12\n3\n"};
  CommandReader<8> reader;
  EXPECT_TRUE(reader.Read(in));

  bool const read{reader.Read(in)};

  EXPECT_TRUE(read);
  EXPECT_EQ(Text(reader.line()), "3");
}

/*!
 * Test that a line of its end alone, which a terminal sends on Enter, is read
 * as an empty line.
 */
TEST(CommandReaderTest, ReadsAnEmptyLine) {
  StringStream in{"\n"};
  CommandReader<8> reader;

  bool const read{reader.Read(in)};

  EXPECT_TRUE(read);
  EXPECT_EQ(Text(reader.line()), "");
}

/*!
 * Test that a line exactly as long as the reader holds is kept whole, and is
 * not too long.
 */
TEST(CommandReaderTest, KeepsALineAsLongAsItsSize) {
  StringStream in{"12345678\n"};
  CommandReader<8> reader;

  EXPECT_TRUE(reader.Read(in));

  EXPECT_EQ(Text(reader.line()), "12345678");
  EXPECT_FALSE(reader.IsTooLong());
}

/*!
 * Test that of a line one char longer than the reader holds its start is
 * kept, and that it is marked as too long.
 */
TEST(CommandReaderTest, CutsALineLongerThanItsSize) {
  StringStream in{"123456789\n"};
  CommandReader<8> reader;

  EXPECT_TRUE(reader.Read(in));

  EXPECT_EQ(Text(reader.line()), "12345678");
  EXPECT_TRUE(reader.IsTooLong());
}

/*!
 * Test that a line after one too long is read as any other, as the long one
 * must not spoil it.
 *
 * - a line of 9 chars for a reader of 8: read, too long
 * - the next line: read whole, and not too long
 */
TEST(CommandReaderTest, ReadsTheLineAfterOneTooLongAsAnyOther) {
  StringStream in{"123456789\n1\n"};
  CommandReader<8> reader;
  EXPECT_TRUE(reader.Read(in));

  EXPECT_TRUE(reader.Read(in));

  EXPECT_EQ(Text(reader.line()), "1");
  EXPECT_FALSE(reader.IsTooLong());
}

/*!
 * Test that a line ended by CR LF, as a terminal on Windows sends it, is read
 * without its CR.
 */
TEST(CommandReaderTest, DropsACarriageReturnBeforeTheEnd) {
  StringStream in{"9 -A3\r\n"};
  CommandReader<8> reader;

  EXPECT_TRUE(reader.Read(in));

  EXPECT_EQ(Text(reader.line()), "9 -A3");
}

/*!
 * Test that a CR LF that comes apart, the CR at the end of one read, is
 * dropped as one that came whole.
 *
 * - the line up to its CR: no line yet
 * - the LF then: the line, without its CR
 */
TEST(CommandReaderTest, DropsACarriageReturnThatCameApartFromTheEnd) {
  StringStream in{"9 -A3\r"};
  CommandReader<8> reader;
  EXPECT_FALSE(reader.Read(in));
  in.Append("\n");

  bool const read{reader.Read(in)};

  EXPECT_TRUE(read);
  EXPECT_EQ(Text(reader.line()), "9 -A3");
}

/*!
 * Test that a CR that no LF follows is kept, as it is a char of the line.
 */
TEST(CommandReaderTest, KeepsACarriageReturnWithinALine) {
  StringStream in{"1\r2\n"};
  CommandReader<8> reader;

  EXPECT_TRUE(reader.Read(in));

  EXPECT_EQ(Text(reader.line()), "1\r2");
}

/*!
 * Test that a CR at the end of one read that no LF follows in the next is
 * kept.
 *
 * - the line up to its CR: no line yet
 * - a char and the end then: the CR kept between them
 */
TEST(CommandReaderTest, KeepsACarriageReturnThatCameApartFromWhatFollows) {
  StringStream in{"1\r"};
  CommandReader<8> reader;
  EXPECT_FALSE(reader.Read(in));
  in.Append("2\n");

  EXPECT_TRUE(reader.Read(in));

  EXPECT_EQ(Text(reader.line()), "1\r2");
}

/*!
 * Test that a CR within a line that comes when the reader is full makes the
 * line too long, as any other char would.
 */
TEST(CommandReaderTest, CutsALineWhoseCarriageReturnFindsItFull) {
  StringStream in{"9 -A3\rX\n"};
  CommandReader<5> reader;

  EXPECT_TRUE(reader.Read(in));

  EXPECT_EQ(Text(reader.line()), "9 -A3");
  EXPECT_TRUE(reader.IsTooLong());
}

/*!
 * Test that of two CRs before the end only the one right before the LF is
 * dropped, as only it belongs to the end.
 */
TEST(CommandReaderTest, DropsOnlyTheLastOfTwoCarriageReturns) {
  StringStream in{"1\r\r\n"};
  CommandReader<8> reader;

  EXPECT_TRUE(reader.Read(in));

  EXPECT_EQ(Text(reader.line()), "1\r");
}

/*!
 * Test that a full reader whose line then ends with CR LF keeps the line as
 * not too long, as the end takes no room.
 */
TEST(CommandReaderTest, KeepsALineAsLongAsItsSizeBeforeACarriageReturn) {
  StringStream in{"9 -A3\r\n"};
  CommandReader<5> reader;

  EXPECT_TRUE(reader.Read(in));

  EXPECT_EQ(Text(reader.line()), "9 -A3");
  EXPECT_FALSE(reader.IsTooLong());
}

/*!
 * Test that a byte above 127, as UTF-8 brings, is kept, though it is a
 * negative char where char is signed.
 */
TEST(CommandReaderTest, KeepsAByteAbove127) {
  StringStream in{"T\xB0\n"};
  CommandReader<8> reader;

  EXPECT_TRUE(reader.Read(in));

  EXPECT_EQ(Text(reader.line()), "T\xB0");
}

}  // namespace
}  // namespace utl_test
