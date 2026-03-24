#pragma once

#include "audio_input.hpp"

#include <cstddef>
#include <mutex>
#include <string>
#include <vector>

namespace audio {

class RingBuffer {
 public:
  explicit RingBuffer(std::size_t capacity_floats);

  void write(const float* data, std::size_t count);
  std::size_t read_available() const;
  std::size_t read(float* out, std::size_t max_count);
  void clear();

 private:
  std::vector<float> buf_;
  std::size_t cap_{};
  std::size_t w_{0};
  std::size_t r_{0};
  mutable std::mutex mut_;
};

class AudioCapture final : public IAudioInput {
 public:
  AudioCapture();
  ~AudioCapture() override;

  AudioCapture(const AudioCapture&) = delete;
  AudioCapture& operator=(const AudioCapture&) = delete;

  bool init_context(std::string& err) override;
  void shutdown_context() override;

  bool enumerate_capture_devices(std::string& err) override;
  const std::vector<CaptureDevice>& devices() const override { return devices_; }

  bool start(const CaptureDevice& dev, std::string& err) override;
  void stop() override;

  unsigned capture_channel_count() const override;
  unsigned sample_rate() const override;
  std::size_t read_interleaved_floats(float* out, std::size_t max_floats) override;

  /// For miniaudio capture callback only (not part of `IAudioInput`).
  void push_capture_floats(const float* data, std::size_t count);

 private:
  struct Impl;
  Impl* impl_{nullptr};
  std::vector<CaptureDevice> devices_;
  RingBuffer ring_;
};

}  // namespace audio
