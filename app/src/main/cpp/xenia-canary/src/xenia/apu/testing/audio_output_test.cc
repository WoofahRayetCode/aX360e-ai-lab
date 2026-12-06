/**
 ******************************************************************************
 * Xenia : Xbox 360 Emulator Research Project                                 *
 ******************************************************************************
 * Released under the BSD license - see LICENSE in the root for more details. *
 ******************************************************************************
 */

#include "xenia/apu/audio_system.h"
#include "xenia/apu/conversion.h"

#include <array>

#include "third_party/catch/include/catch.hpp"
#include "xe_audio_gap_fade.h"

namespace xe::apu::test {

TEST_CASE("Audio pump catches up after delays without an unbounded burst",
          "[apu][pacing]") {
  constexpr uint64_t interval = AudioSystem::kAudioPumpInterval;
  constexpr uint64_t now = 1000000;

  REQUIRE(AudioSystem::NextAudioPumpDeadline(0, now, interval) ==
          now + interval);
  REQUIRE(AudioSystem::NextAudioPumpDeadline(now + interval, now, interval,
                                             0) == now + 2 * interval);
  REQUIRE(AudioSystem::NextAudioPumpDeadline(now - interval, now, interval,
                                             0) == now);

  uint64_t deadline = now - 20 * interval;
  for (int i = 0; i < 3; ++i) {
    deadline =
        AudioSystem::NextAudioPumpDeadline(deadline, now, interval, 0);
    REQUIRE(deadline <= now);
  }
  deadline =
      AudioSystem::NextAudioPumpDeadline(deadline, now, interval, 0);
  REQUIRE(deadline == now + interval);
}

TEST_CASE("Audio pump primes a bounded software lead buffer",
          "[apu][pacing]") {
  constexpr uint64_t interval = AudioSystem::kAudioPumpInterval;
  constexpr uint64_t now = 1000000;

  REQUIRE(AudioSystem::NextAudioPumpDeadline(0, now, interval, 8) == now);
  REQUIRE(AudioSystem::NextAudioPumpDeadline(now, now, interval, 2) == now);
  REQUIRE(AudioSystem::NextAudioPumpDeadline(now, now, interval, 1) ==
          now + interval);
  REQUIRE(AudioSystem::NextAudioPumpDeadline(now + interval, now, interval,
                                             0) == now + 2 * interval);
}

TEST_CASE("5.1 stereo downmix preserves rear channel direction",
          "[apu][conversion]") {
  constexpr size_t kSamples = 4;
  std::array<float, 6 * kSamples> input{};
  std::array<float, 2 * kSamples> output{};
  input[4 * kSamples] = xe::byte_swap(1.0f);
  input[5 * kSamples + 1] = xe::byte_swap(1.0f);
  input[2 * kSamples + 2] = xe::byte_swap(1.0f);
  input[3] = xe::byte_swap(0.5f);
  input[kSamples + 3] = xe::byte_swap(-0.25f);

  conversion::sequential_6_BE_to_interleaved_2_LE(output.data(), input.data(),
                                                  kSamples);
  REQUIRE(output[0] == Approx(0.4f));
  REQUIRE(output[1] == Approx(0.0f));
  REQUIRE(output[2] == Approx(0.0f));
  REQUIRE(output[3] == Approx(0.4f));
  REQUIRE(output[4] == Approx(0.2f));
  REQUIRE(output[5] == Approx(0.2f));
  REQUIRE(output[6] == Approx(0.2f));
  REQUIRE(output[7] == Approx(-0.1f));
}

TEST_CASE("Audio gaps fade the last stereo sample to silence",
          "[apu][underrun]") {
  std::array<float, 2 * 128> output{};
  output.fill(1.0f);
  aaudio::FadeGapToSilence(output.data(), 128, 0.75f, -0.5f);
  REQUIRE(output[0] == Approx(0.75f * 63.0f / 64.0f));
  REQUIRE(output[1] == Approx(-0.5f * 63.0f / 64.0f));
  for (size_t frame = 63; frame < 128; ++frame) {
    REQUIRE(output[frame * 2] == 0.0f);
    REQUIRE(output[frame * 2 + 1] == 0.0f);
  }

  output.fill(1.0f);
  aaudio::FadeGapToSilence(output.data(), 1, 0.75f, -0.5f);
  REQUIRE(output[0] == 0.0f);
  REQUIRE(output[1] == 0.0f);
}

}  // namespace xe::apu::test
