#include "device_prefs.hpp"

#include "miniaudio.h"

#include <cstring>
#include <fstream>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace prefs {

namespace {

constexpr char kMagic[] = "AVDEV1\n";

}  // namespace

std::filesystem::path prefs_file_path() {
#ifdef _WIN32
  char buf[MAX_PATH];
  DWORD n = GetModuleFileNameA(nullptr, buf, MAX_PATH);
  if (n == 0 || n >= MAX_PATH) {
    return std::filesystem::path("last_input_device.prefs");
  }
  return std::filesystem::path(buf).parent_path() / "last_input_device.prefs";
#else
  return std::filesystem::current_path() / "last_input_device.prefs";
#endif
}

bool load_saved_device(std::vector<std::uint8_t>& device_id, std::string& name) {
  device_id.clear();
  name.clear();

  std::ifstream in(prefs_file_path(), std::ios::binary);
  if (!in) return false;

  char magic[7] = {};
  in.read(magic, 7);
  if (std::strncmp(magic, kMagic, 7) != 0) return false;

  std::uint32_t name_len = 0;
  in.read(reinterpret_cast<char*>(&name_len), 4);
  if (!in || name_len > 4096) return false;

  name.resize(name_len);
  if (name_len) in.read(name.data(), name_len);
  if (!in) return false;

  std::uint32_t id_len = 0;
  in.read(reinterpret_cast<char*>(&id_len), 4);
  if (!in || id_len != sizeof(ma_device_id)) return false;

  device_id.resize(id_len);
  in.read(reinterpret_cast<char*>(device_id.data()), id_len);
  return static_cast<bool>(in);
}

bool save_device(const std::vector<std::uint8_t>& device_id, const std::string& name) {
  if (device_id.size() != sizeof(ma_device_id)) return false;

  std::ofstream out(prefs_file_path(), std::ios::binary | std::ios::trunc);
  if (!out) return false;

  out.write(kMagic, 7);
  std::uint32_t name_len = static_cast<std::uint32_t>(name.size());
  out.write(reinterpret_cast<const char*>(&name_len), 4);
  if (name_len) out.write(name.data(), name_len);
  std::uint32_t id_len = static_cast<std::uint32_t>(device_id.size());
  out.write(reinterpret_cast<const char*>(&id_len), 4);
  out.write(reinterpret_cast<const char*>(device_id.data()), device_id.size());
  return static_cast<bool>(out);
}

}  // namespace prefs
