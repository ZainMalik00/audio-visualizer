#pragma once

#include "raylib.h"

#include <vector>

namespace app {

class SparklesMode {
 public:
  struct Sparkle {
    float x, y;
    float vx, vy;
    float life;
    Color col;
  };

  void clear();
  void update_and_spawn(const std::vector<float>& mono_history, float visual_gain, int wave_x0, int wave_y,
                        int wave_w, int wave_h);
  void draw() const;

 private:
  static constexpr int kSparkleMax = 480;
  std::vector<Sparkle> sparkles_;
};

}  // namespace app
