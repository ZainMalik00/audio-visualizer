#include "visualizer_state.hpp"

#include "raylib.h"

#include <algorithm>
#include <cmath>

namespace app {

void VisualizerState::reset_session_defaults() {
  mono_history_.clear();
  mono_history_.reserve(8192);
  peak_ = 0.f;
  rms_smooth_ = 0.f;
  visual_gain_ = kDefaultVisualGain;
  visual_mode_ = VisualMode::kClassic;
  sparkles_.clear();
  fireworks_.clear();
  fireworks_.reset_chord_state();
}

void VisualizerState::recompute_peak_rms_() {
  float peak = 0.f;
  float rms = 0.f;
  if (!mono_history_.empty()) {
    std::size_t n = mono_history_.size();
    std::size_t start = (n > 2048) ? (n - 2048) : 0;
    for (std::size_t i = start; i < n; ++i) {
      float v = std::abs(mono_history_[i]);
      peak = std::max(peak, v);
      rms += mono_history_[i] * mono_history_[i];
    }
    rms = std::sqrt(rms / static_cast<float>(n - start));
  }
  peak_ = peak;
  rms_smooth_ = rms_smooth_ * 0.85f + rms * 0.15f;
}

void VisualizerState::ingest_audio(audio::IAudioInput& audio) {
  if (scratch_.size() < kScratchCap) scratch_.resize(kScratchCap);
  unsigned ch = std::max(1u, audio.capture_channel_count());
  std::size_t got = audio.read_interleaved_floats(scratch_.data(), kScratchCap);
  for (std::size_t i = 0; i + ch <= got; i += ch) {
    float s = 0.f;
    for (unsigned c = 0; c < ch; ++c) s += scratch_[i + c];
    s /= static_cast<float>(ch);
    mono_history_.push_back(s);
  }
  if (mono_history_.size() > kMonoCap) {
    mono_history_.erase(mono_history_.begin(),
                        mono_history_.begin() +
                            static_cast<std::ptrdiff_t>(mono_history_.size() - kMonoCap));
  }
  recompute_peak_rms_();
}

void VisualizerState::handle_input(audio::IAudioInput& audio, bool& out_return_to_picker) {
  out_return_to_picker = false;

  if (IsKeyPressed(KEY_EQUAL) || IsKeyPressed(KEY_KP_ADD)) {
    visual_gain_ = std::min(512.f, visual_gain_ * 1.15f);
  }
  if (IsKeyPressed(KEY_MINUS) || IsKeyPressed(KEY_KP_SUBTRACT)) {
    visual_gain_ = std::max(0.25f, visual_gain_ / 1.15f);
  }
  if (IsKeyPressed(KEY_LEFT_BRACKET)) {
    visual_gain_ = std::max(0.25f, visual_gain_ / 1.5f);
  }
  if (IsKeyPressed(KEY_RIGHT_BRACKET)) {
    visual_gain_ = std::min(512.f, visual_gain_ * 1.5f);
  }
  if (IsKeyPressed(KEY_ZERO)) {
    visual_gain_ = kDefaultVisualGain;
  }

  if (IsKeyPressed(KEY_V)) {
    const VisualMode prev = visual_mode_;
    visual_mode_ = static_cast<VisualMode>((static_cast<int>(visual_mode_) + 1) % 3);
    if (prev == VisualMode::kSparkles && visual_mode_ != VisualMode::kSparkles) sparkles_.clear();
    if (prev == VisualMode::kFireworks && visual_mode_ != VisualMode::kFireworks) fireworks_.clear();
    if (visual_mode_ == VisualMode::kFireworks && prev != VisualMode::kFireworks) {
      fireworks_.reset_chord_state();
      fireworks_.clear();
    }
  }

  if (IsKeyPressed(KEY_ESCAPE)) {
    audio.stop();
    out_return_to_picker = true;
    visual_mode_ = VisualMode::kClassic;
    sparkles_.clear();
    fireworks_.clear();
    fireworks_.reset_chord_state();
  }
}

void VisualizerState::step(audio::IAudioInput& audio, int screen_w, int screen_h) {
  const int wave_y = 340;
  const int wave_h = 280;
  const int wave_x0 = 40;
  const int wave_w = screen_w - 80;

  if (visual_mode_ == VisualMode::kClassic) {
    spectrum_.update(mono_history_, visual_gain_);
  }
  if (visual_mode_ == VisualMode::kSparkles) {
    sparkles_.update_and_spawn(mono_history_, visual_gain_, wave_x0, wave_y, wave_w, wave_h);
  }
  if (visual_mode_ == VisualMode::kFireworks) {
    fireworks_.update(mono_history_, audio.sample_rate(), screen_w, screen_h);
  }
}

void VisualizerState::draw(int screen_w, int screen_h) {
  BeginDrawing();
  ClearBackground(Color{12, 12, 18, 255});

  if (visual_mode_ == VisualMode::kClassic) {
    spectrum_.draw(screen_w, screen_h, mono_history_, visual_gain_, rms_smooth_);
  } else if (visual_mode_ == VisualMode::kSparkles) {
    sparkles_.draw();
  } else {
    fireworks_.draw();
  }

  const float peak_vis = peak_ * visual_gain_;
  const float rms_vis = rms_smooth_ * visual_gain_;

  DrawText("Visualizer — Esc: device | V: cycle mode | +/- or [/]: gain | 0: reset gain", 20, 12, 18, GRAY);
  DrawText(TextFormat("Gain: %.1fx  |  raw peak %.4f  raw RMS %.4f  |  scaled peak %.2f  scaled RMS %.2f",
                      visual_gain_, peak_, rms_smooth_, peak_vis, rms_vis),
           20, 34, 18, LIGHTGRAY);
  if (visual_mode_ == VisualMode::kSparkles) {
    DrawText("Mode: Sparkles (peaks along waveform strip)", 20, 56, 18, Color{180, 180, 200, 255});
  }
  if (visual_mode_ == VisualMode::kFireworks) {
    const chord::ChordGuessResult& chord_result = fireworks_.last_result();
    DrawText("Mode: Fireworks (chroma + triad guess; burst on chord change)", 20, 56, 18,
             Color{200, 190, 160, 255});
    DrawText(TextFormat("Note/Chord: %s  (score %.2f)", chord_result.label, chord_result.score), 20, 78, 20,
             Color{255, 220, 160, 255});
  }

  EndDrawing();
}

}  // namespace app
