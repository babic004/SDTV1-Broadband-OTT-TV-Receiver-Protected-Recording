// I_StoragePAL — interno skladište (TR-SW-12, -14, -19, -27; interfaces.md Sek. 7).
//
// "Interna lokacija" = svaka putanja čiji realpath leži unutar data_root (Q-60). Sve ostalo je eksterno.
#pragma once
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>

namespace o03 {

namespace fs = std::filesystem;

class StoragePal {
 public:
  explicit StoragePal(fs::path dataRoot);

  const fs::path& dataRoot() const { return dataRoot_; }

  // Slobodan prostor (MB) na fajl sistemu na kome je putanja.
  int64_t freeMegabytes(const fs::path& path) const;

  // Korisnik unosi putanju relativnu u odnosu na data_root (Q-61) — dozvoljena je i apsolutna.
  // Vraća apsolutnu putanju samo ako je interna; inače nullopt (→ 400 EXTERNAL_PATH).
  std::optional<fs::path> resolveInternalPath(const std::string& userPath) const;
  bool isInternal(const fs::path& path) const;

  // Veličina direktorijuma u bajtovima.
  static uint64_t directorySize(const fs::path& dir);

 private:
  fs::path dataRoot_;
};

}  // namespace o03
