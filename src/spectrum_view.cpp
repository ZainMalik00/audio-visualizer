#include "spectrum_view.hpp"

#include "fft_radix2.hpp"

#include "raylib.h"

#include <algorithm>
#include <cmath>
#include <complex>

namespace app {

namespace {

constexpr int kFftN = 512;
constexpr float kPi = 3.14159265f;

void spectrum_from_mono(const std::vector<float>& mono, float visual_gain, float* out_bars, int n_bars) {
  std::vector<std::complex<float>> buf(static_cast<std::size_t>(kFftN));
  const int have = static_cast<int>(mono.size());
  const int start = (have >= kFftN) ? (have - kFftN) : 0;
  const int pad = kFftN - (have - start);
  for (int i = 0; i < kFftN; ++i) {
    const float w = 0.5f * (1.f - std::cos(2.f * kPi * static_cast<float>(i) / static_cast<float>(kFftN - 1)));
    float s = 0.f;
    if (have >= kFftN) {
      s = mono[static_cast<std::size_t>(start + i)] * w;
    } else if (i >= pad) {
      s = mono[static_cast<std::size_t>(i - pad)] * w;
    }
    s *= visual_gain;
    buf[static_cast<std::size_t>(i)] = {s, 0.f};
  }
  fft_radix2(buf.data(), kFftN);
  const int bins = kFftN / 2;
  for (int b = 0; b < n_bars; ++b) {
    float sum = 0.f;
    int i0 = 1 + (b * (bins - 1)) / n_bars;
    int i1 = 1 + ((b + 1) * (bins - 1)) / n_bars;
    i1 = std::max(i0 + 1, i1);
    for (int i = i0; i < i1; ++i) sum += std::abs(buf[static_cast<std::size_t>(i)]);
    out_bars[b] = sum / static_cast<float>(i1 - i0);
  }
}

}  // namespace

void SpectrumView::update(const std::vector<float>& mono, float visual_gain) {
  spectrum_from_mono(mono, visual_gain, spec_, kSpecBars);
}

void SpectrumView::draw(int screen_w, int screen_h, const std::vector<float>& mono, float visual_gain,
                        float rms_smooth) const {
  constexpr int bar_area_y = 80;
  constexpr int bar_area_h = 200;
  constexpr int wave_y = 340;
  constexpr int wave_h = 280;

  float max_spec = 0.0001f;
  for (int b = 0; b < kSpecBars; ++b) max_spec = std::max(max_spec, spec_[b]);
  int bw = (screen_w - 80) / kSpecBars;
  for (int b = 0; b < kSpecBars; ++b) {
    float h = (spec_[b] / max_spec) * static_cast<float>(bar_area_h - 10);
    int x = 40 + b * bw;
    DrawRectangle(x, bar_area_y + bar_area_h - static_cast<int>(h), bw - 4, static_cast<int>(h),
                  Color{100, 200, 255, 255});
  }

  DrawRectangleLines(40, wave_y, screen_w - 80, wave_h, DARKGRAY);
  const int wave_w = screen_w - 80;
  int count = static_cast<int>(mono.size());
  int take = std::min(wave_w, count);
  if (take > 1) {
    for (int x = 0; x < take; ++x) {
      float s = mono[static_cast<std::size_t>(count - take + x)] * visual_gain;
      s = std::tanh(s);
      int px = 40 + x;
      int py = wave_y + wave_h / 2 - static_cast<int>(s * static_cast<float>(wave_h / 2) * 0.95f);
      py = std::clamp(py, wave_y + 2, wave_y + wave_h - 2);
      DrawPixel(px, py, RAYWHITE);
    }
  }

  const float meter_drive = rms_smooth * visual_gain;
  const float meter_norm = 1.f - std::exp(-18.f * meter_drive);
  float meter_w = 600.f * std::clamp(meter_norm, 0.f, 1.f);
  DrawRectangle(40, screen_h - 50, 600, 22, DARKGRAY);
  DrawRectangle(40, screen_h - 50, static_cast<int>(meter_w), 22, Color{80, 220, 120, 255});
}

}  // namespace app
