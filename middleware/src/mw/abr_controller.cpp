#include "mw/abr_controller.h"

#include <algorithm>

namespace o03 {

std::string qualityLabel(int height) { return height > 0 ? std::to_string(height) + "p" : std::string("?"); }

const char* AbrController::toString(Reason reason) {
  switch (reason) {
    case Reason::None: return "none";
    case Reason::Start: return "start";
    case Reason::Network: return "network";
    case Reason::Recovered: return "recovered";
    case Reason::Manual: return "manual";
  }
  return "?";
}

void AbrController::setCapHeight(int height) {
  std::lock_guard<std::mutex> lock(mutex_);
  height = std::max(0, height);
  if (height != capHeight_) {
    capHeight_ = height;
    capChanged_ = true;
    stable_ = 0;
  }
}

int AbrController::capHeight() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return capHeight_;
}

void AbrController::addSample(int64_t bytes, double seconds) {
  if (bytes <= 0) return;
  double bps = double(bytes) * 8.0 / std::max(seconds, 0.001);
  std::lock_guard<std::mutex> lock(mutex_);
  if (!hasEstimate_) {
    fast_ = slow_ = bps;
    hasEstimate_ = true;
  } else {
    fast_ = params_.alphaFast * bps + (1 - params_.alphaFast) * fast_;
    slow_ = params_.alphaSlow * bps + (1 - params_.alphaSlow) * slow_;
  }
  last_ = bps;
}

bool AbrController::hasEstimate() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return hasEstimate_;
}

double AbrController::estimateBps() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return hasEstimate_ ? std::min(fast_, slow_) : 0.0;
}

// Najviši dozvoljeni kvalitet (ručni izbor = gornja granica). Ako je granica ispod svih, najniži kvalitet.
size_t AbrController::topAllowed(const std::vector<VideoRep>& reps) const {
  if (capHeight_ <= 0) return 0;
  for (size_t i = 0; i < reps.size(); ++i)
    if (reps[i].height <= capHeight_) return i;
  return reps.size() - 1;
}

// Najviši kvalitet od `from` naniže koji staje u propusnost `bps` (sa rezervom); inače najniži.
size_t AbrController::fit(const std::vector<VideoRep>& reps, size_t from, int64_t audioBandwidth, double bps) const {
  for (size_t i = from; i < reps.size(); ++i)
    if (double(reps[i].bandwidth + audioBandwidth) <= bps * params_.safety) return i;
  return reps.size() - 1;
}

AbrController::Decision AbrController::choose(const std::vector<VideoRep>& reps, int current, int64_t audioBandwidth,
                                              double lastDownloadSeconds, double segmentSeconds) {
  Decision d;
  if (reps.empty()) return d;
  std::lock_guard<std::mutex> lock(mutex_);
  size_t top = topAllowed(reps);
  double estimate = hasEstimate_ ? std::min(fast_, slow_) : 0.0;
  // Za pad se gleda i poslednje merenje, da bi reakcija na naglo pogoršanje bila odmah.
  double pessimistic = hasEstimate_ ? std::min(estimate, last_) : 0.0;

  if (current < 0 || size_t(current) >= reps.size()) {           // početak kanala
    d.index = hasEstimate_ ? fit(reps, top, audioBandwidth, pessimistic) : top;
    d.reason = Reason::Start;
    capChanged_ = false;
    stable_ = 0;
    return d;
  }
  size_t cur = size_t(current);
  d.index = cur;

  if (capChanged_) {                                            // korisnik je promenio ručni izbor
    capChanged_ = false;
    stable_ = 0;
    // Uvek Manual, i kada nivo ostaje isti: UI mora da osveži oznaku (npr. „1080p · Auto” → „1080p”).
    d.index = hasEstimate_ ? fit(reps, top, audioBandwidth, pessimistic) : top;
    d.reason = Reason::Manual;
    return d;
  }
  if (cur < top) {                                              // iznad granice (npr. promenjen kanal)
    d.index = hasEstimate_ ? fit(reps, top, audioBandwidth, pessimistic) : top;
    d.reason = Reason::Manual;
    stable_ = 0;
    return d;
  }
  // Pad: tekući kvalitet ne staje u procenu ili je poslednji segment stigao presporo.
  bool slow = lastDownloadSeconds > params_.slowRatio * segmentSeconds;
  if (!hasEstimate_) {               // još nijedno merenje (npr. prvi segment istekao bez ijednog bajta)
    if (slow && cur + 1 < reps.size()) {
      d.index = cur + 1;
      d.reason = Reason::Network;
    }
    return d;
  }
  size_t down = fit(reps, top, audioBandwidth, pessimistic);
  if (down > cur || (slow && cur + 1 < reps.size())) {
    d.index = std::max(down, slow ? cur + 1 : cur);
    d.reason = Reason::Network;
    stable_ = 0;
    return d;
  }

  // Rast: jedan korak naviše, tek kada upStableSegments UZASTOPNIH merenja (ne prosek — on posle brze mreže
  // dugo ostaje visok) ima dovoljno rezerve i za viši kvalitet.
  if (cur > top) {
    const VideoRep& up = reps[cur - 1];
    if (std::min(estimate, last_) >= params_.upFactor * double(up.bandwidth + audioBandwidth)) {
      if (++stable_ >= params_.upStableSegments) {
        stable_ = 0;
        d.index = cur - 1;
        d.reason = Reason::Recovered;
      }
    } else {
      stable_ = 0;
    }
  }
  return d;
}

}  // namespace o03
