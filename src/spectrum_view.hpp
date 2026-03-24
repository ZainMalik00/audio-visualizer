#pragma once

#include <vector>

namespace app {

class SpectrumView {
 public:
  void update(const std::vector<float>& mono, float visual_gain);
  void draw(int screen_w, int screen_h, const std::vector<float>& mono, float visual_gain,
            float rms_smooth) const;

 private:
  static constexpr int kFftN = 512;
  static constexpr int kSpecBars = 32;
  float spec_[kSpecBars]{};
};

}  // namespace app
