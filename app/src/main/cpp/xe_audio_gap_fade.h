#ifndef AX360E_XE_AUDIO_GAP_FADE_H
#define AX360E_XE_AUDIO_GAP_FADE_H

#include <algorithm>
#include <cstdint>

namespace xe::apu::aaudio {

inline void FadeGapToSilence(float* output, uint32_t frames, float left,
                             float right) {
  const uint32_t fade_frames = std::min(frames, uint32_t(64));
  for (uint32_t i = 0; i < fade_frames; ++i) {
    float gain = float(fade_frames - i - 1) / float(fade_frames);
    output[i * 2] = left * gain;
    output[i * 2 + 1] = right * gain;
  }
  std::fill(output + fade_frames * 2, output + frames * 2, 0.0f);
}

}  // namespace xe::apu::aaudio

#endif  // AX360E_XE_AUDIO_GAP_FADE_H
