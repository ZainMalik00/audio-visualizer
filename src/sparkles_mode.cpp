#include "sparkles_mode.hpp"

#include <algorithm>
#include <cmath>

namespace app {

namespace {

constexpr int kSparkleMax = 480;
constexpr float kSparklePeakThresh = 0.12f;
constexpr float kSparkleJitter = 6.f;
constexpr float kSparkleLifeDecay = 1.f / 28.f;
constexpr float kSparkleVelScale = 2.8f;

void update_sparkles(std::vector<SparklesMode::Sparkle>& sparkles) {
  std::size_t i = 0;
  while (i < sparkles.size()) {
    SparklesMode::Sparkle& s = sparkles[i];
    s.x += s.vx;
    s.y += s.vy;
    s.vx *= 0.96f;
    s.vy *= 0.96f;
    s.life -= kSparkleLifeDecay;
    if (s.life <= 0.f) {
      sparkles[i] = sparkles.back();
      sparkles.pop_back();
    } else {
      ++i;
    }
  }
}

void spawn_sparkles_from_peaks(std::vector<SparklesMode::Sparkle>& sparkles,
                               const std::vector<float>& mono_history, float visual_gain, int wave_x0,
                               int wave_y, int wave_w, int wave_h) {
  const int count = static_cast<int>(mono_history.size());
  const int take = std::min(wave_w, count);
  if (take < 3) return;
  const int base = count - take;
  for (int i = 1; i < take - 1; ++i) {
    float s0 = mono_history[static_cast<std::size_t>(base + i - 1)];
    float s1 = mono_history[static_cast<std::size_t>(base + i)];
    float s2 = mono_history[static_cast<std::size_t>(base + i + 1)];
    float a0 = std::abs(s0);
    float a1 = std::abs(s1);
    float a2 = std::abs(s2);
    if (!(a1 > a0 && a1 > a2)) continue;
    if (a1 * visual_gain < kSparklePeakThresh) continue;
    float shaped = std::tanh(s1 * visual_gain);
    int py = wave_y + wave_h / 2 - static_cast<int>(shaped * static_cast<float>(wave_h / 2) * 0.95f);
    py = std::clamp(py, wave_y + 2, wave_y + wave_h - 2);
    int px = wave_x0 + i;
    float strength = std::clamp((a1 * visual_gain - kSparklePeakThresh) * 4.f, 0.f, 1.f);
    int burst = 1 + static_cast<int>(strength * 3.f);
    for (int b = 0; b < burst && static_cast<int>(sparkles.size()) < kSparkleMax; ++b) {
      SparklesMode::Sparkle sp{};
      sp.x = px + static_cast<float>(GetRandomValue(-static_cast<int>(kSparkleJitter),
                                                      static_cast<int>(kSparkleJitter)));
      sp.y = py + static_cast<float>(GetRandomValue(-static_cast<int>(kSparkleJitter),
                                                      static_cast<int>(kSparkleJitter)));
      sp.vx = static_cast<float>(GetRandomValue(-100, 100)) / 100.f * kSparkleVelScale;
      sp.vy = static_cast<float>(GetRandomValue(-100, 100)) / 100.f * kSparkleVelScale;
      sp.life = 1.f;
      sp.col = Color{static_cast<unsigned char>(GetRandomValue(220, 255)),
                     static_cast<unsigned char>(GetRandomValue(200, 255)),
                     static_cast<unsigned char>(GetRandomValue(120, 255)), 255};
      sparkles.push_back(sp);
    }
  }
}

}  // namespace

void SparklesMode::clear() { sparkles_.clear(); }

void SparklesMode::update_and_spawn(const std::vector<float>& mono_history, float visual_gain, int wave_x0,
                                    int wave_y, int wave_w, int wave_h) {
  update_sparkles(sparkles_);
  spawn_sparkles_from_peaks(sparkles_, mono_history, visual_gain, wave_x0, wave_y, wave_w, wave_h);
}

void SparklesMode::draw() const {
  for (const Sparkle& s : sparkles_) {
    DrawCircleV(Vector2{s.x, s.y}, 2.5f, ColorAlpha(s.col, s.life));
    DrawCircleV(Vector2{s.x, s.y}, 1.f, ColorAlpha(WHITE, s.life * 0.85f));
  }
}

}  // namespace app
