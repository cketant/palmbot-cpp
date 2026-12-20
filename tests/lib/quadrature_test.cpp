#include <gtest/gtest.h>

#include <initializer_list>

#include "lib/quadrature.h"

namespace {

  // Feed a sequence of states through the decoder, starting from the first one
  int decode(std::initializer_list<std::uint8_t> states) {
    int position = 0;
    auto it = states.begin();
    std::uint8_t previous = *it++;
    for (; it != states.end(); ++it) {
      position += Quadrature::step(previous, *it);
      previous = *it;
    }
    return position;
  }

}

TEST(QuadratureTests, packsState) {
  EXPECT_EQ(Quadrature::state(false, false), 0b00);
  EXPECT_EQ(Quadrature::state(false, true), 0b01);
  EXPECT_EQ(Quadrature::state(true, false), 0b10);
  EXPECT_EQ(Quadrature::state(true, true), 0b11);
}

TEST(QuadratureTests, forwardCycleCountsUp) {
  EXPECT_EQ(decode({0b00, 0b10, 0b11, 0b01, 0b00}), 4);
}

TEST(QuadratureTests, backwardCycleCountsDown) {
  EXPECT_EQ(decode({0b00, 0b01, 0b11, 0b10, 0b00}), -4);
}

TEST(QuadratureTests, reversalCancels) {
  // Forward 3, back 1
  EXPECT_EQ(decode({0b00, 0b10, 0b11, 0b01, 0b11}), 2);
}

TEST(QuadratureTests, singleLineGlitchCancels) {
  // B dips low and straight back up while sitting at 11
  EXPECT_EQ(decode({0b11, 0b10, 0b11}), 0);
}

TEST(QuadratureTests, noChangeIsZero) {
  for (std::uint8_t s = 0; s < 4; s++) EXPECT_EQ(Quadrature::step(s, s), 0);
}

TEST(QuadratureTests, invalidJumpIsZero) {
  // Both lines changed at once: an edge was missed, so don't guess a direction
  EXPECT_EQ(Quadrature::step(0b00, 0b11), 0);
  EXPECT_EQ(Quadrature::step(0b11, 0b00), 0);
  EXPECT_EQ(Quadrature::step(0b01, 0b10), 0);
  EXPECT_EQ(Quadrature::step(0b10, 0b01), 0);
}
