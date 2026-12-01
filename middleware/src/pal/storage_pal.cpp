#include "pal/storage_pal.h"

#include <sys/statvfs.h>

namespace o03 {

StoragePal::StoragePal(fs::path dataRoot) : dataRoot_(std::move(dataRoot)) {
  std::error_code ec;
  fs::create_directories(dataRoot_, ec);
  dataRoot_ = fs::weakly_canonical(dataRoot_, ec);
}

int64_t StoragePal::freeMegabytes(const fs::path& path) const {
  struct statvfs info {};
  fs::path probe = path;
  std::error_code ec;
  while (!probe.empty() && !fs::exists(probe, ec)) probe = probe.parent_path();
  if (::statvfs(probe.empty() ? "/" : probe.c_str(), &info) != 0) return 0;
  return int64_t(info.f_bavail) * int64_t(info.f_frsize) / (1024 * 1024);
}

bool StoragePal::isInternal(const fs::path& path) const {
  std::error_code ec;
  fs::path real = fs::weakly_canonical(path, ec);   // razrešava "..", simboličke linkove do postojećeg dela
  if (ec) return false;
  auto root = dataRoot_.lexically_normal().string();
  auto candidate = real.lexically_normal().string();
  return candidate == root || candidate.rfind(root + "/", 0) == 0;
}

std::optional<fs::path> StoragePal::resolveInternalPath(const std::string& userPath) const {
  if (userPath.empty()) return std::nullopt;
  fs::path p(userPath);
  fs::path full = p.is_absolute() ? p : dataRoot_ / p;
  if (!isInternal(full)) return std::nullopt;
  std::error_code ec;
  return fs::weakly_canonical(full, ec);
}

uint64_t StoragePal::directorySize(const fs::path& dir) {
  uint64_t total = 0;
  std::error_code ec;
  for (auto it = fs::recursive_directory_iterator(dir, ec); !ec && it != fs::recursive_directory_iterator();
       it.increment(ec)) {
    if (it->is_regular_file(ec)) total += it->file_size(ec);
  }
  return total;
}

}  // namespace o03
