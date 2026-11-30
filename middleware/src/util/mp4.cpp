#include "util/mp4.h"

#include <cstring>
#include <functional>

namespace o03::mp4 {
namespace {

struct Box {
  std::string type;
  size_t offset;   // početak kutije
  size_t size;     // ukupna veličina
  size_t header;   // 8 ili 16 bajtova
};

uint32_t be32(const std::string& d, size_t pos) {
  return (uint32_t(uint8_t(d[pos])) << 24) | (uint32_t(uint8_t(d[pos + 1])) << 16) |
         (uint32_t(uint8_t(d[pos + 2])) << 8) | uint32_t(uint8_t(d[pos + 3]));
}

uint64_t be64(const std::string& d, size_t pos) { return (uint64_t(be32(d, pos)) << 32) | be32(d, pos + 4); }

void put32(std::string& d, size_t pos, uint32_t v) {
  for (int i = 0; i < 4; ++i) d[pos + i] = char((v >> (24 - 8 * i)) & 0xFF);
}

void put64(std::string& d, size_t pos, uint64_t v) {
  put32(d, pos, uint32_t(v >> 32));
  put32(d, pos + 4, uint32_t(v & 0xFFFFFFFF));
}

// Obilazi kutije u opsegu [start, end). Vraća false ako struktura nije ispravna.
bool forEachBox(const std::string& d, size_t start, size_t end, const std::function<void(const Box&)>& visit) {
  size_t offset = start;
  while (offset < end) {
    if (offset + 8 > end) return false;
    uint64_t size = be32(d, offset);
    size_t header = 8;
    if (size == 1) {
      if (offset + 16 > end) return false;
      size = be64(d, offset + 8);
      header = 16;
    } else if (size == 0) {
      size = end - offset;
    }
    if (size < header || offset + size > end) return false;
    visit(Box{d.substr(offset + 4, 4), offset, size_t(size), header});
    offset += size;
  }
  return true;
}

// Poziva visit za svaku 'tfdt' kutiju u moof/traf.
void forEachTfdt(const std::string& d, const std::function<void(const Box&)>& visit) {
  forEachBox(d, 0, d.size(), [&](const Box& moof) {
    if (moof.type != "moof") return;
    forEachBox(d, moof.offset + moof.header, moof.offset + moof.size, [&](const Box& traf) {
      if (traf.type != "traf") return;
      forEachBox(d, traf.offset + traf.header, traf.offset + traf.size, [&](const Box& box) {
        if (box.type == "tfdt") visit(box);
      });
    });
  });
}

}  // namespace

bool looksLikeMediaSegment(const std::string& data) {
  if (data.size() < 16) return false;
  bool first = true, firstOk = false, hasMoof = false, hasMdat = false;
  bool structureOk = forEachBox(data, 0, data.size(), [&](const Box& box) {
    if (first) {
      firstOk = box.type == "styp" || box.type == "sidx" || box.type == "moof" || box.type == "emsg";
      first = false;
    }
    hasMoof |= box.type == "moof";
    hasMdat |= box.type == "mdat";
  });
  return structureOk && firstOk && hasMoof && hasMdat;
}

std::optional<uint64_t> readBaseMediaDecodeTime(const std::string& segment) {
  std::optional<uint64_t> result;
  forEachTfdt(segment, [&](const Box& box) {
    if (result) return;
    size_t pos = box.offset + box.header;
    uint8_t version = uint8_t(segment[pos]);
    result = version == 1 ? be64(segment, pos + 4) : uint64_t(be32(segment, pos + 4));
  });
  return result;
}

bool writeBaseMediaDecodeTime(std::string& segment, uint64_t value) {
  bool written = false;
  forEachTfdt(segment, [&](const Box& box) {
    size_t pos = box.offset + box.header;
    uint8_t version = uint8_t(segment[pos]);
    if (version == 1) put64(segment, pos + 4, value);
    else put32(segment, pos + 4, uint32_t(value));
    written = true;
  });
  return written;
}

void writeSequenceNumber(std::string& segment, uint32_t value) {
  forEachBox(segment, 0, segment.size(), [&](const Box& moof) {
    if (moof.type != "moof") return;
    forEachBox(segment, moof.offset + moof.header, moof.offset + moof.size, [&](const Box& box) {
      if (box.type == "mfhd") put32(segment, box.offset + box.header + 4, value);
    });
  });
}

std::string stripTopLevelBox(const std::string& data, const char type[4]) {
  std::string out;
  out.reserve(data.size());
  bool ok = forEachBox(data, 0, data.size(), [&](const Box& box) {
    if (box.type != std::string(type, 4)) out.append(data, box.offset, box.size);
  });
  return ok ? out : data;
}

std::optional<uint32_t> readTimescale(const std::string& initSegment) {
  size_t pos = initSegment.find("mdhd");
  if (pos == std::string::npos || pos + 4 + 24 > initSegment.size()) return std::nullopt;
  size_t content = pos + 4;                    // posle tipa kutije
  uint8_t version = uint8_t(initSegment[content]);
  size_t timescalePos = content + 4 + (version == 1 ? 16 : 8);
  return be32(initSegment, timescalePos);
}

}  // namespace o03::mp4
