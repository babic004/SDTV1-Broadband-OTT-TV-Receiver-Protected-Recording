// Osnovne operacije nad fajlovima, zajedničke za PAL module.
#pragma once
#include <filesystem>
#include <optional>
#include <string>

namespace o03::files {

namespace fs = std::filesystem;

std::optional<std::string> readFile(const fs::path& path);

// Upis koji preživljava nestanak struje: tmp → fsync → rename → fsync direktorijuma (AD-05).
bool atomicWrite(const fs::path& path, const std::string& data, unsigned mode = 0644);

// Upis novog fajla sa fsync (segment snimka, TR-SW-12).
bool writeDurable(const fs::path& path, const std::string& data);

}  // namespace o03::files
