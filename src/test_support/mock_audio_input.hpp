#pragma once

#include "audio_input.hpp"

#include <cstddef>
#include <deque>
#include <string>
#include <vector>

namespace audio {

/// In-memory `IAudioInput` for unit tests: no miniaudio, no hardware.
class MockAudioInput final : public IAudioInput {
 public:
  bool context_ok{true};
  bool enum_ok{true};
  bool start_ok{true};
  unsigned mock_channels{1};
  unsigned mock_sample_rate{48000};
  std::vector<CaptureDevice> devices_;

  void add_device(CaptureDevice dev) { devices_.push_back(std::move(dev)); }

  /// Enqueue one interleaved frame (length = channel count).
  void push_interleaved_frame(const float* frame, std::size_t channel_count) {
    for (std::size_t c = 0; c < channel_count; ++c) queue_.push_back(frame[c]);
  }

  void push_mono(float sample) { queue_.push_back(sample); }

  bool init_context(std::string& err) override {
    err.clear();
    return context_ok;
  }

  void shutdown_context() override { active_ = false; }

  bool enumerate_capture_devices(std::string& err) override {
    err.clear();
    return enum_ok;
  }

  const std::vector<CaptureDevice>& devices() const override { return devices_; }

  bool start(const CaptureDevice& /*dev*/, std::string& err) override {
    err.clear();
    if (!start_ok) return false;
    active_ = true;
    return true;
  }

  void stop() override {
    active_ = false;
    queue_.clear();
  }

  unsigned capture_channel_count() const override { return mock_channels; }

  unsigned sample_rate() const override { return mock_sample_rate; }

  std::size_t read_interleaved_floats(float* out, std::size_t max_floats) override {
    if (!active_ || max_floats == 0) return 0;
    std::size_t n = 0;
    while (n < max_floats && !queue_.empty()) {
      out[n++] = queue_.front();
      queue_.pop_front();
    }
    return n;
  }

 private:
  bool active_{false};
  std::deque<float> queue_;
};

}  // namespace audio
