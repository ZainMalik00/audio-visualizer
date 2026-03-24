#pragma once

#include "audio_input.hpp"
#include "fireworks_mode.hpp"
#include "sparkles_mode.hpp"
#include "spectrum_view.hpp"

#include <cstddef>
#include <vector>

namespace app {

enum class VisualMode { kClassic, kSparkles, kFireworks };

class VisualizerState {
 public:
  void reset_session_defaults();

  void ingest_audio(audio::IAudioInput& audio);
  void handle_input(audio::IAudioInput& audio, bool& out_return_to_picker);
  void step(audio::IAudioInput& audio, int screen_w, int screen_h);
  void draw(int screen_w, int screen_h);

 private:
  void recompute_peak_rms_();

  std::vector<float> mono_history_;
  std::vector<float> scratch_;
  float peak_{0.f};
  float rms_smooth_{0.f};
  float visual_gain_{40.f};
  VisualMode visual_mode_{VisualMode::kClassic};

  SpectrumView spectrum_;
  SparklesMode sparkles_;
  FireworksMode fireworks_;

  static constexpr float kDefaultVisualGain = 40.f;
  static constexpr std::size_t kScratchCap = 16384;
  static constexpr std::size_t kMonoCap = 16000;
};

}  // namespace app
