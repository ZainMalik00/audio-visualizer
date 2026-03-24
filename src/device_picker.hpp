#pragma once

#include "audio_input.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace app {

struct PickerUpdateResult {
  bool entered_visualize{false};
  audio::CaptureDevice chosen{};
};

class DevicePicker {
 public:
  void set_audio_init_error(std::string err);
  void set_saved_device_id(const std::vector<std::uint8_t>& id);

  /// Call when returning to the device list so devices are re-enumerated.
  void request_refresh() { need_enum_ = true; }

  PickerUpdateResult update(audio::IAudioInput& audio, int screen_w, int screen_h);
  void draw(const audio::IAudioInput& audio, int screen_w, int screen_h) const;

 private:
  void refresh_devices_(audio::IAudioInput& audio);
  static int find_saved_selection_(const std::vector<audio::CaptureDevice>& devices,
                                   const std::vector<std::uint8_t>& saved_id);

  std::string audio_err_;
  std::vector<std::uint8_t> saved_id_;
  std::string picker_err_;
  std::string saved_hint_;
  int scroll_{0};
  int selected_{0};
  bool need_enum_{true};
};

}  // namespace app
