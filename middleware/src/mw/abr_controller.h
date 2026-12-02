// Adaptive streaming — izbor video kvaliteta (TR-SW-30, REQ-49, REQ-40; Q-130, Q-132).
//
// Kvalitet bira middleware, a ne Shaka: Shaka čita segmente sa 127.0.0.1 i meri brzinu localhost-a, dok
// stvarnu mrežu ka head-end-u vidi samo middleware. Procena propusnosti je EWMA nad merenjima preuzimanja
// segmenata. Pravila:
//   * pad odmah: kada kvalitet više ne staje u procenu (sa rezervom) ili kada segment stiže presporo;
//   * rast oprezno: korak po korak, tek posle nekoliko uzastopnih segmenata sa dovoljno rezerve;
//   * ručni izbor korisnika je GORNJA GRANICA (Auto = bez granice); ispod nje važi automatika.
#pragma once
#include <cstdint>
#include <mutex>
#include <string>
#include <vector>

namespace o03 {

struct VideoRep {
  std::string id;                       // MPD Representation@id (npr. "v720"; stari kanali: "video")
  int width = 0, height = 0;
  int64_t bandwidth = 0;                // MPD @bandwidth (vršni bitrate, b/s)
  std::string codecs;
};

std::string qualityLabel(int height);   // 720 → "720p"

class AbrController {
 public:
  struct Params {
    double alphaFast = 0.5, alphaSlow = 0.15;   // EWMA (procena = manja od dve, kao kod Shaka-e)
    double safety = 0.85;          // kvalitet staje ako (video + audio) ≤ procena × safety
    double upFactor = 1.3;         // rast: procena ≥ upFactor × (sledeći viši kvalitet + audio) ...
    int upStableSegments = 3;      // ... toliko segmenata zaredom
    double slowRatio = 0.8;        // segment preuzet za > slowRatio × trajanje segmenta → hitan pad
  };

  enum class Reason { None, Start, Network, Recovered, Manual };

  struct Decision {
    size_t index = 0;              // indeks u listi kvaliteta (sortirana od najvišeg bitrate-a)
    Reason reason = Reason::None;  // None = bez promene
  };

  AbrController() = default;
  explicit AbrController(Params params) : params_(params) {}

  // Ručni izbor (Settings → Video → Kvalitet slike): visina u pikselima, 0 = Auto.
  void setCapHeight(int height);
  int capHeight() const;

  // Jedno merenje: preuzeto `bytes` bajtova za `seconds` sekundi.
  void addSample(int64_t bytes, double seconds);
  bool hasEstimate() const;
  double estimateBps() const;

  // Kvalitet za sledeći segment. `current` = trenutni indeks ili -1 (početak kanala).
  // `lastDownloadSeconds` = trajanje poslednjeg preuzimanja segmenta (< 0 ako ga nema).
  Decision choose(const std::vector<VideoRep>& reps, int current, int64_t audioBandwidth,
                  double lastDownloadSeconds, double segmentSeconds);

  static const char* toString(Reason reason);

 private:
  size_t topAllowed(const std::vector<VideoRep>& reps) const;
  size_t fit(const std::vector<VideoRep>& reps, size_t from, int64_t audioBandwidth, double bps) const;

  Params params_;
  mutable std::mutex mutex_;
  int capHeight_ = 0;
  bool capChanged_ = false;
  bool hasEstimate_ = false;
  double fast_ = 0, slow_ = 0, last_ = 0;   // b/s
  int stable_ = 0;
};

}  // namespace o03
