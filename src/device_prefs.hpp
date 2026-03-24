#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace prefs {

std::filesystem::path prefs_file_path();

bool load_saved_device(std::vector<std::uint8_t>& device_id, std::string& name);
bool save_device(const std::vector<std::uint8_t>& device_id, const std::string& name);

}  // namespace prefs
