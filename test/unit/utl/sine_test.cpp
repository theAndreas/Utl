// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Sine and Cosine: the table of a quarter wave, mirrored for the others.

#include <gtest/gtest.h>
#include <utl/sine.h>

#include "test/support/fixtures/unit/utl/sine_fixture.h"

namespace utl_test {
namespace {

/*!
 * Test that Sine() gives the sine of each eighth of a turn, and of the steps
 * beside a quarter, a half and the end of the turn, where the table of a
 * quarter wave is mirrored for the other quarters.
 */
TEST_P(SineTest, ReturnsTheSineOfTheAngle) {
  AngleCase const& sample{GetParam()};

  EXPECT_EQ(utl::Sine(sample.angle), sample.expected);
}

INSTANTIATE_TEST_SUITE_P(
    Angles, SineTest,
    testing::Values(AngleCase{"Zero", 0, 0}, AngleCase{"OneStep", 1, 3},
                    AngleCase{"AnEighth", 32, 90},
                    AngleCase{"OneStepBeforeAQuarter", 63, 127},
                    AngleCase{"AQuarter", 64, 127},
                    AngleCase{"OneStepBeyondAQuarter", 65, 127},
                    AngleCase{"ThreeEighths", 96, 90},
                    AngleCase{"OneStepBeforeAHalf", 127, 3},
                    AngleCase{"AHalf", 128, 0},
                    AngleCase{"OneStepBeyondAHalf", 129, -3},
                    AngleCase{"FiveEighths", 160, -90},
                    AngleCase{"ThreeQuarters", 192, -127},
                    AngleCase{"SevenEighths", 224, -90},
                    AngleCase{"TheLastStep", 255, -3}),
    NameOfAngle);

/*!
 * Test that Cosine() gives the cosine of each quarter turn, an eighth and the
 * last step: the cosine is the sine a quarter turn further, which wraps around
 * past the end of the turn.
 */
TEST_P(CosineTest, ReturnsTheCosineOfTheAngle) {
  AngleCase const& sample{GetParam()};

  EXPECT_EQ(utl::Cosine(sample.angle), sample.expected);
}

INSTANTIATE_TEST_SUITE_P(Angles, CosineTest,
                         testing::Values(AngleCase{"Zero", 0, 127},
                                         AngleCase{"AnEighth", 32, 90},
                                         AngleCase{"AQuarter", 64, 0},
                                         AngleCase{"AHalf", 128, -127},
                                         AngleCase{"ThreeQuarters", 192, 0},
                                         AngleCase{"TheLastStep", 255, 127}),
                         NameOfAngle);

}  // namespace
}  // namespace utl_test
