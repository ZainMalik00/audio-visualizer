#include "chord_chroma.hpp"
#include "fft_radix2.hpp"

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstring>

namespace chord {

namespace {

constexpr int kChromaFftN = 2048;
constexpr float kPi = 3.14159265f;
constexpr float kEmaAlpha = 0.25f;
constexpr float kMinConfidence = 0.55f;
constexpr int kDebounceFrames = 2;
constexpr float kFreqMin = 70.f;
constexpr float kFreqMax = 5000.f;
/* Idle / line noise: skip chord template match so we do not latch onto a random triad. */
constexpr float kSilencePeakAbs = 0.0022f;
constexpr float kSilenceRmsAbs = 0.00085f;

void l2_normalize(float* v, int n) {
  float s = 0.f;
  for (int i = 0; i < n; ++i) s += v[i] * v[i];
  s = std::sqrt(s);
  if (s < 1e-8f) return;
  for (int i = 0; i < n; ++i) v[i] /= s;
}

/// Map energy into pitch classes with fractional MIDI (soft binning). Optional harmonic fold for DI guitar.
void add_chroma_at_frequency(float chroma[12], float freq_hz, float weight) {
  if (freq_hz < kFreqMin || freq_hz > kFreqMax || weight <= 0.f) return;
  const float midi = 69.f + 12.f * std::log2(freq_hz / 440.f);
  float c = std::fmod(midi, 12.f);
  if (c < 0.f) c += 12.f;
  const int i0 = static_cast<int>(std::floor(c));
  const float frac = c - static_cast<float>(i0);
  const int i1 = (i0 + 1) % 12;
  chroma[i0] += weight * (1.f - frac);
  chroma[i1] += weight * frac;
}

void add_chroma_with_harmonic_fold(float chroma[12], float freq_hz, float mag) {
  add_chroma_at_frequency(chroma, freq_hz, mag);
  /* Line / electric guitar: lots of energy in harmonics — fold down toward implied fundamentals. */
  add_chroma_at_frequency(chroma, freq_hz * 0.5f, mag * 0.42f);
  add_chroma_at_frequency(chroma, freq_hz / 3.f, mag * 0.28f);
}

void build_template(float* t, int root, bool minor) {
  for (int i = 0; i < 12; ++i) t[i] = 0.f;
  t[root % 12] = 1.f;
  t[(root + (minor ? 3 : 4)) % 12] = 1.f;
  t[(root + 7) % 12] = 1.f;
  l2_normalize(t, 12);
}

void root_to_label(char* out, std::size_t cap, int root, bool minor) {
  static const char* names[] = {"C",  "C#", "D",  "D#", "E",  "F",
                                "F#", "G",  "G#", "A",  "A#", "B"};
  if (cap < 8) return;
  std::strncpy(out, names[root % 12], cap - 1);
  out[cap - 1] = '\0';
  if (minor) std::strncat(out, "m", cap - std::strlen(out) - 1);
}

}  // namespace

void reset(ChordChromaState& state) {
  state = ChordChromaState{};
}

ChordGuessResult update_guess(const std::vector<float>& mono, unsigned sample_rate, ChordChromaState& state) {
  ChordGuessResult out{};
  std::strncpy(out.label, "—", sizeof(out.label));

  if (sample_rate == 0 || static_cast<int>(mono.size()) < kChromaFftN) {
    return out;
  }

  const float fs = static_cast<float>(sample_rate);
  std::vector<std::complex<float>> buf(static_cast<std::size_t>(kChromaFftN));
  const int have = static_cast<int>(mono.size());
  const int start = have - kChromaFftN;

  float peak_abs = 0.f;
  float sum_sq = 0.f;
  for (int i = 0; i < kChromaFftN; ++i) {
    const float s = mono[static_cast<std::size_t>(start + i)];
    const float a = std::abs(s);
    if (a > peak_abs) peak_abs = a;
    sum_sq += s * s;
  }
  const float win_rms = std::sqrt(sum_sq / static_cast<float>(kChromaFftN));
  if (peak_abs < kSilencePeakAbs && win_rms < kSilenceRmsAbs) {
    state.pending_frames = 0;
    state.stable_valid = false;
    state.pending_root = 0;
    state.pending_minor = false;
    state.stable_root = 0;
    state.stable_minor = false;
    state.ema_init = false;
    for (int i = 0; i < 12; ++i) state.ema[i] = 0.f;
    std::strncpy(out.label, "—", sizeof(out.label));
    out.score = 0.f;
    return out;
  }

  float chroma_inst[12]{};
  for (int i = 0; i < kChromaFftN; ++i) {
    const float w = 0.5f * (1.f - std::cos(2.f * kPi * static_cast<float>(i) / static_cast<float>(kChromaFftN - 1)));
    float s = mono[static_cast<std::size_t>(start + i)] * w;
    buf[static_cast<std::size_t>(i)] = {s, 0.f};
  }
  fft_radix2(buf.data(), kChromaFftN);

  for (int k = 1; k < kChromaFftN / 2; ++k) {
    const float f = static_cast<float>(k) * fs / static_cast<float>(kChromaFftN);
    if (f < kFreqMin || f > kFreqMax) continue;
    const float mag = std::abs(buf[static_cast<std::size_t>(k)]);
    add_chroma_with_harmonic_fold(chroma_inst, f, mag);
  }
  l2_normalize(chroma_inst, 12);

  if (!state.ema_init) {
    for (int i = 0; i < 12; ++i) state.ema[i] = chroma_inst[i];
    state.ema_init = true;
  } else {
    for (int i = 0; i < 12; ++i) {
      state.ema[i] = (1.f - kEmaAlpha) * state.ema[i] + kEmaAlpha * chroma_inst[i];
    }
  }

  float work[12];
  for (int i = 0; i < 12; ++i) work[i] = state.ema[i];
  l2_normalize(work, 12);

  float best_score = -1.f;
  int best_root = 0;
  bool best_minor = false;
  float tmpl[12];
  for (int r = 0; r < 12; ++r) {
    build_template(tmpl, r, false);
    float d = 0.f;
    for (int i = 0; i < 12; ++i) d += work[i] * tmpl[i];
    if (d > best_score) {
      best_score = d;
      best_root = r;
      best_minor = false;
    }
    build_template(tmpl, r, true);
    d = 0.f;
    for (int i = 0; i < 12; ++i) d += work[i] * tmpl[i];
    if (d > best_score) {
      best_score = d;
      best_root = r;
      best_minor = true;
    }
  }

  out.score = best_score;

  if (best_score < kMinConfidence) {
    state.pending_frames = 0;
    if (state.stable_valid) root_to_label(out.label, sizeof(out.label), state.stable_root, state.stable_minor);
    else std::strncpy(out.label, "—", sizeof(out.label));
    return out;
  }

  const bool same_pending =
      (best_root == state.pending_root && best_minor == state.pending_minor && state.pending_frames > 0);
  if (same_pending) {
    state.pending_frames++;
  } else {
    state.pending_root = best_root;
    state.pending_minor = best_minor;
    state.pending_frames = 1;
  }

  if (state.pending_frames >= kDebounceFrames) {
    const bool changed = !state.stable_valid || state.stable_root != state.pending_root ||
                         state.stable_minor != state.pending_minor;
    state.stable_root = state.pending_root;
    state.stable_minor = state.pending_minor;
    state.stable_valid = true;
    out.chord_changed = changed;
  }

  if (state.stable_valid) {
    root_to_label(out.label, sizeof(out.label), state.stable_root, state.stable_minor);
  } else if (best_score >= kMinConfidence) {
    root_to_label(out.label, sizeof(out.label), best_root, best_minor);
  } else {
    std::strncpy(out.label, "—", sizeof(out.label));
  }
  return out;
}

}  // namespace chord
