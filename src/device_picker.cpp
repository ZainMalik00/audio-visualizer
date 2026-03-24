#include "device_picker.hpp"

#include "raylib.h"

#include <algorithm>

namespace app {

void DevicePicker::set_audio_init_error(std::string err) { audio_err_ = std::move(err); }

void DevicePicker::set_saved_device_id(const std::vector<std::uint8_t>& id) { saved_id_ = id; }

void DevicePicker::refresh_devices_(audio::IAudioInput& audio) {
  picker_err_.clear();
  if (!audio.enumerate_capture_devices(picker_err_)) return;
}

int DevicePicker::find_saved_selection_(const std::vector<audio::CaptureDevice>& devices,
                                        const std::vector<std::uint8_t>& saved_id) {
  if (saved_id.empty()) return 0;
  for (std::size_t i = 0; i < devices.size(); ++i) {
    if (audio::device_ids_equal(devices[i].device_id, saved_id)) return static_cast<int>(i);
  }
  return -1;
}

PickerUpdateResult DevicePicker::update(audio::IAudioInput& audio, int screen_w, int screen_h) {
  PickerUpdateResult out{};

  if (need_enum_ && audio_err_.empty()) {
    refresh_devices_(audio);
    if (picker_err_.empty()) {
      const int found = find_saved_selection_(audio.devices(), saved_id_);
      if (found >= 0) {
        selected_ = found;
        saved_hint_.clear();
      } else {
        selected_ = 0;
        if (!saved_id_.empty()) saved_hint_ = "Saved device not found — pick an input.";
        else saved_hint_.clear();
      }
      scroll_ = std::max(0, selected_ - 8);
    }
    need_enum_ = false;
  }

  if (IsKeyPressed(KEY_F5)) {
    need_enum_ = true;
    picker_err_.clear();
    saved_hint_.clear();
  }

  constexpr int line_h = 28;
  constexpr int list_top = 100;
  const int list_h = screen_h - list_top - 80;
  const int visible = std::max(1, list_h / line_h);

  if (IsKeyPressed(KEY_DOWN)) {
    if (!audio.devices().empty()) {
      selected_ = std::min(static_cast<int>(audio.devices().size()) - 1, selected_ + 1);
      if (selected_ >= scroll_ + visible) scroll_ = selected_ - visible + 1;
    }
  }
  if (IsKeyPressed(KEY_UP)) {
    selected_ = std::max(0, selected_ - 1);
    if (selected_ < scroll_) scroll_ = selected_;
  }
  if (IsKeyPressed(KEY_PAGE_DOWN) && !audio.devices().empty()) {
    selected_ = std::min(static_cast<int>(audio.devices().size()) - 1, selected_ + 10);
    if (selected_ >= scroll_ + visible) scroll_ = selected_ - visible + 1;
  }
  if (IsKeyPressed(KEY_PAGE_UP)) {
    selected_ = std::max(0, selected_ - 10);
    if (selected_ < scroll_) scroll_ = selected_;
  }

  const Vector2 mouse = GetMousePosition();
  if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    const Rectangle list_bounds{40.f, static_cast<float>(list_top), static_cast<float>(screen_w - 80),
                                static_cast<float>(list_h)};
    if (CheckCollisionPointRec(mouse, list_bounds)) {
      int idx = static_cast<int>((mouse.y - list_top) / line_h) + scroll_;
      if (idx >= 0 && idx < static_cast<int>(audio.devices().size())) selected_ = idx;
    }
  }

  if (IsKeyPressed(KEY_ENTER) && !audio.devices().empty()) {
    const auto& dev = audio.devices()[static_cast<std::size_t>(selected_)];
    std::string err;
    if (audio.start(dev, err)) {
      picker_err_.clear();
      saved_hint_.clear();
      out.entered_visualize = true;
      out.chosen = dev;
    } else {
      picker_err_ = err;
    }
  }

  return out;
}

void DevicePicker::draw(const audio::IAudioInput& audio, int screen_w, int screen_h) const {
  constexpr int line_h = 28;
  constexpr int list_top = 100;
  const int list_h = screen_h - list_top - 80;

  BeginDrawing();
  ClearBackground(BLACK);
  DrawText("Select audio input (Up/Down, Enter, mouse). F5: refresh.", 40, 30, 22, RAYWHITE);
  if (!saved_hint_.empty()) DrawText(saved_hint_.c_str(), 40, 58, 18, ORANGE);
  if (!picker_err_.empty()) DrawText(picker_err_.c_str(), 40, 76, 18, RED);
  if (audio_err_.empty() && audio.devices().empty() && !need_enum_) {
    DrawText("No capture devices found. F5 to retry.", 40, list_top, 20, GRAY);
  }
  if (!audio_err_.empty()) {
    DrawText(TextFormat("Audio init failed: %s", audio_err_.c_str()), 40, list_top, 20, RED);
  }

  int y = list_top;
  for (int i = scroll_; i < static_cast<int>(audio.devices().size()); ++i) {
    if (y + line_h > list_top + list_h) break;
    const char* nm = audio.devices()[static_cast<std::size_t>(i)].name.c_str();
    Color col = (i == selected_) ? SKYBLUE : RAYWHITE;
    if (i == selected_) DrawRectangle(35, y - 2, screen_w - 70, line_h, Color{30, 30, 60, 255});
    DrawText(nm, 50, y, 20, col);
    y += line_h;
  }

  EndDrawing();
}

}  // namespace app
