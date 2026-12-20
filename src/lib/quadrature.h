#pragma once

#include <array>
#include <cstdint>

/**
 * Quadrature (x4) decoding for a two-channel incremental encoder.
 *
 * The A and B lines form a 2-bit state, (A << 1) | B, that steps through
 *   forward:  00 -> 10 -> 11 -> 01 -> 00
 *   backward: 00 -> 01 -> 11 -> 10 -> 00
 * with one bit changing per edge. A glitch on one line steps away and back,
 * so it counts +1 then -1 and cancels out.
 */
namespace Quadrature {

  /**
   * Step for each (previous << 2) | current state pair: +1 forward, -1 backward,
   * 0 for no change or an invalid jump (both lines changed, so an edge was missed)
   */
  inline constexpr std::array<std::int8_t, 16> kStepTable{
  //  current: 00  01  10  11
               0, -1, +1,  0,   // previous 00
              +1,  0,  0, -1,   // previous 01
              -1,  0,  0, +1,   // previous 10
               0, +1, -1,  0,   // previous 11
  };

  /**
   * Pack the two line levels into a state
   */
  constexpr std::uint8_t state(bool a, bool b) {
    return static_cast<std::uint8_t>((a ? 0b10 : 0) | (b ? 0b01 : 0));
  }

  /**
   * Signed step for a transition between two states
   */
  constexpr std::int8_t step(std::uint8_t previous, std::uint8_t current) {
    return kStepTable[((previous & 0b11) << 2) | (current & 0b11)];
  }

}
