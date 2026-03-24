#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace audio {

struct CaptureDevice {
  std::string name;
  std::vector<std::uint8_t> device_id;
};

bool device_ids_equal(const std::vector<std::uint8_t>& a, const std::vector<std::uint8_t>& b);

class IAudioInput {
 public:
  virtual ~IAudioInput() = default;

  virtual bool init_context(std::string& err) = 0;
  virtual void shutdown_context() = 0;
  virtual bool enumerate_capture_devices(std::string& err) = 0;
  virtual const std::vector<CaptureDevice>& devices() const = 0;
  virtual bool start(const CaptureDevice& dev, std::string& err) = 0;
  virtual void stop() = 0;
  virtual unsigned capture_channel_count() const = 0;
  virtual unsigned sample_rate() const = 0;
  /// Consumes up to `max_floats` interleaved samples from the capture path; returns count read.
  virtual std::size_t read_interleaved_floats(float* out, std::size_t max_floats) = 0;
};

}  // namespace audio
