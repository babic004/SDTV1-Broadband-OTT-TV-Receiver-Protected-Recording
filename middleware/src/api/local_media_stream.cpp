#include "api/local_media_stream.h"

namespace o03 {

using httplib::Request;
using httplib::Response;

namespace {

void sendData(Response& res, const std::optional<std::string>& data, const char* contentType) {
  if (!data) {
    res.status = 404;
    return;
  }
  res.set_content(*data, contentType);
}

const char* initType(const std::string& track) { return track == "audio" ? "audio/mp4" : "video/mp4"; }

}  // namespace

LocalMediaStream::LocalMediaStream(const Config& config, LiveReceiver& live, PvrControl& pvr)
    : config_(config), live_(live), pvr_(pvr) {}

void LocalMediaStream::registerRoutes(httplib::Server& s) {
  std::string origin = "http://" + config_.bind + ":" + std::to_string(config_.apiPort);
  s.set_default_headers({{"Access-Control-Allow-Origin", origin}, {"Cache-Control", "no-cache"}});
  s.Options(".*", [](const Request&, Response& res) { res.status = 204; });

  // ---- Live TV
  s.Get(R"(/media/live/([\w-]+)/manifest\.mpd)", [this](const Request& req, Response& res) {
    sendData(res, live_.manifest(req.matches[1]), "application/dash+xml");
  });
  // track = "audio" ili id video kvaliteta iz MPD-a ("video" kod starih kanala, npr. "v1080" kod ABR kanala)
  s.Get(R"(/media/live/([\w-]+)/init-(\w+)\.mp4)", [this](const Request& req, Response& res) {
    sendData(res, live_.initSegment(req.matches[1], req.matches[2]), initType(req.matches[2]));
  });
  s.Get(R"(/media/live/([\w-]+)/(\w+)/(\d+)\.m4s)", [this](const Request& req, Response& res) {
    sendData(res, live_.mediaSegment(req.matches[1], req.matches[2], std::stoll(req.matches[3])),
             "video/iso.segment");
  });

  // ---- reprodukcija snimka (sistemska funkcija za dekriptovanje u PvrControl → I_SystemCryptoPAL)
  s.Get(R"(/media/playback/([\w-]+)/manifest\.mpd)", [this](const Request& req, Response& res) {
    sendData(res, pvr_.playbackManifest(req.matches[1]), "application/dash+xml");
  });
  s.Get(R"(/media/playback/([\w-]+)/(p\d+)/init-(video|audio)\.mp4)", [this](const Request& req, Response& res) {
    sendData(res, pvr_.playbackInit(req.matches[1], req.matches[2], req.matches[3]), initType(req.matches[3]));
  });
  s.Get(R"(/media/playback/([\w-]+)/(p\d+)/(video|audio)/(\d+)\.m4s)", [this](const Request& req, Response& res) {
    auto [status, data] = pvr_.playbackSegment(req.matches[1], req.matches[2], req.matches[3],
                                               std::stoll(req.matches[4]));
    res.status = status;
    if (status == 200) res.set_content(data, "video/iso.segment");
  });
}

}  // namespace o03
