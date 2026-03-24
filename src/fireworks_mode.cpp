#include "fireworks_mode.hpp"

#include "raymath.h"

#include <algorithm>
#include <cmath>

namespace app {

namespace {

constexpr float kFireworkLifeDecay = 1.f / 48.f;
constexpr float kFireworkGravity = 0.11f;
constexpr float kFireworkDrag = 0.984f;

}  // namespace

void FireworksMode::update_particles_() {
  std::size_t i = 0;
  while (i < particles_.size()) {
    FireworkParticle& p = particles_[i];
    p.vy += kFireworkGravity;
    p.vx *= kFireworkDrag;
    p.vy *= kFireworkDrag;
    p.x += p.vx;
    p.y += p.vy;
    p.life -= kFireworkLifeDecay;
    if (p.life <= 0.f) {
      particles_[i] = particles_.back();
      particles_.pop_back();
    } else {
      ++i;
    }
  }
}

void FireworksMode::spawn_burst_(int screen_w, int screen_h, Color tint) {
  const float cx = screen_w * 0.5f + static_cast<float>(GetRandomValue(-140, 140));
  const float cy = static_cast<float>(screen_h - 35 + GetRandomValue(-12, 12));
  const int n = GetRandomValue(48, 76);
  for (int k = 0; k < n && static_cast<int>(particles_.size()) < kFireworkMax; ++k) {
    const float deg = static_cast<float>(GetRandomValue(-128, -52));
    const float rad = deg * DEG2RAD;
    const float spd = static_cast<float>(GetRandomValue(360, 920)) / 55.f;
    FireworkParticle p{};
    p.x = cx;
    p.y = cy;
    p.vx = std::cos(rad) * spd;
    p.vy = std::sin(rad) * spd;
    p.life = 1.f;
    p.col = Color{static_cast<unsigned char>(std::clamp(static_cast<int>(tint.r) + GetRandomValue(-25, 25), 0, 255)),
                  static_cast<unsigned char>(std::clamp(static_cast<int>(tint.g) + GetRandomValue(-25, 25), 0, 255)),
                  static_cast<unsigned char>(std::clamp(static_cast<int>(tint.b) + GetRandomValue(-25, 25), 0, 255)),
                  255};
    particles_.push_back(p);
  }
}

void FireworksMode::clear() { particles_.clear(); }

void FireworksMode::reset_chord_state() {
  chord::reset(chord_state_);
  last_result_ = chord::ChordGuessResult{};
}

chord::ChordGuessResult FireworksMode::update(const std::vector<float>& mono, unsigned sample_rate,
                                              int screen_w, int screen_h) {
  last_result_ = chord::update_guess(mono, sample_rate, chord_state_);
  update_particles_();
  if (last_result_.chord_changed) {
    const float hue = static_cast<float>(chord_state_.stable_root) * 30.f;
    const float sat = chord_state_.stable_minor ? 0.82f : 0.62f;
    const Color tint = ColorFromHSV(hue, sat, 0.98f);
    spawn_burst_(screen_w, screen_h, tint);
  }
  return last_result_;
}

void FireworksMode::draw() const {
  for (const FireworkParticle& p : particles_) {
    DrawCircleV(Vector2{p.x, p.y}, 3.2f, ColorAlpha(p.col, p.life));
    DrawCircleV(Vector2{p.x, p.y}, 1.2f, ColorAlpha(WHITE, p.life * 0.7f));
  }
}

}  // namespace app
