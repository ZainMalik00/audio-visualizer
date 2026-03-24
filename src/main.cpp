#include "audio_capture.hpp"
#include "device_picker.hpp"
#include "device_prefs.hpp"
#include "visualizer_state.hpp"

#include "raylib.h"

#include <string>
#include <vector>

namespace {

enum class AppState { kPickDevice, kVisualize };

}  // namespace

int main() {
  constexpr int screen_w = 1280;
  constexpr int screen_h = 720;

  SetConfigFlags(FLAG_MSAA_4X_HINT);
  InitWindow(screen_w, screen_h, "audio visualizer");
  SetTargetFPS(60);

  audio::AudioCapture audio_impl;
  audio::IAudioInput& audio = audio_impl;

  std::string audio_err;
  if (!audio.init_context(audio_err)) {
    TraceLog(LOG_ERROR, "%s", audio_err.c_str());
  }

  app::DevicePicker picker;
  picker.set_audio_init_error(audio_err);

  std::vector<unsigned char> saved_id;
  {
    std::string prefs_name;
    prefs::load_saved_device(saved_id, prefs_name);
  }

  app::VisualizerState visualizer;

  AppState state = AppState::kPickDevice;

  while (!WindowShouldClose()) {
    if (state == AppState::kPickDevice) {
      picker.set_saved_device_id(saved_id);
      const app::PickerUpdateResult r = picker.update(audio, screen_w, screen_h);
      if (r.entered_visualize) {
        prefs::save_device(r.chosen.device_id, r.chosen.name);
        saved_id = r.chosen.device_id;
        visualizer.reset_session_defaults();
        state = AppState::kVisualize;
      }
      picker.draw(audio, screen_w, screen_h);
    } else {
      visualizer.ingest_audio(audio);
      bool return_to_picker = false;
      visualizer.handle_input(audio, return_to_picker);
      visualizer.step(audio, screen_w, screen_h);
      visualizer.draw(screen_w, screen_h);
      if (return_to_picker) {
        state = AppState::kPickDevice;
        picker.request_refresh();
      }
    }
  }

  audio.stop();
  audio.shutdown_context();
  CloseWindow();
  return 0;
}
