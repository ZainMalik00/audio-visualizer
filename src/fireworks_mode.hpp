#pragma once

#include "chord_chroma.hpp"

#include "raylib.h"

#include <vector>

namespace app {

class FireworksMode {
 public:
  void clear();
  void reset_chord_state();

  /// Advances simulation and chroma/chord; returns latest guess (same as `last_result()`).
  chord::ChordGuessResult update(const std::vector<float>& mono, unsigned sample_rate, int screen_w,
                                 int screen_h);

  void draw() const;
  const chord::ChordGuessResult& last_result() const { return last_result_; }

 private:
  struct FireworkParticle {
    float x, y;
    float vx, vy;
    float life;
    Color col;
  };

  void update_particles_();
  void spawn_burst_(int screen_w, int screen_h, Color tint);

  static constexpr int kFireworkMax = 450;
  std::vector<FireworkParticle> particles_;
  chord::ChordChromaState chord_state_{};
  chord::ChordGuessResult last_result_{};
};

}  // namespace app
