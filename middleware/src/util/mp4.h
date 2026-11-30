// Minimalno čitanje i izmena ISO BMFF (fMP4) kutija koje su nam potrebne:
//  - provera da li bajtovi liče na medijski segment (posle dešifrovanja, TR-SW-17),
//  - čitanje i upis 'tfdt' (baseMediaDecodeTime) i 'mfhd' (sequence_number) — za "SIGNAL LOST" (Q-125),
//  - timescale iz init segmenta (mdhd).
#pragma once
#include <cstdint>
#include <optional>
#include <string>

namespace o03::mp4 {

// true ako se ceo bafer deli na ispravne kutije, prva je styp/sidx/moof/emsg i postoje 'moof' i 'mdat'.
// Pogrešan XOR ključ daje "slučajne" bajtove, pa ova provera tada ne prolazi.
bool looksLikeMediaSegment(const std::string& data);

std::optional<uint64_t> readBaseMediaDecodeTime(const std::string& segment);
bool writeBaseMediaDecodeTime(std::string& segment, uint64_t value);
void writeSequenceNumber(std::string& segment, uint32_t value);

// Uklanja sve kutije datog tipa sa najvišeg nivoa (npr. "sidx").
std::string stripTopLevelBox(const std::string& data, const char type[4]);

std::optional<uint32_t> readTimescale(const std::string& initSegment);

}  // namespace o03::mp4
