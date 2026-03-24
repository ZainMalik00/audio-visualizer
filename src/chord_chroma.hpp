#pragma once

#include <vector>

namespace chord {

struct ChordChromaState {
  float ema[12]{};
  bool ema_init = false;
  int pending_root = 0;
  bool pending_minor = false;
  int pending_frames = 0;
  int stable_root = 0;
  bool stable_minor = false;
  bool stable_valid = false;
};

struct ChordGuessResult {
  char label[12]{};
  float score = 0.f;
  bool chord_changed = false;
};

void reset(ChordChromaState& state);

/// Hann-windowed FFT chroma, EMA, triad match, debounced `chord_changed` for display / triggers.
ChordGuessResult update_guess(const std::vector<float>& mono, unsigned sample_rate, ChordChromaState& state);

}  // namespace chord
