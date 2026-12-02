#include "api/web_control_api.h"

#include <chrono>

#include "util/log.h"

namespace o03 {

using nlohmann::json;
using httplib::Request;
using httplib::Response;

namespace {

void sendJson(Response& res, int status, const json& body) {
  res.status = status;
  res.set_content(body.dump(), "application/json; charset=utf-8");
}

void sendResult(Response& res, const OpResult& result) {
  if (result.code.empty()) {
    sendJson(res, result.status, result.data);
  } else {
    json body = {{"error", {{"code", result.code}, {"message", result.message}}}};
    if (!result.data.empty()) body["error"]["details"] = result.data;
    sendJson(res, result.status, body);
  }
}

json bodyOf(const Request& req) {
  if (req.body.empty()) return json::object();
  try {
    return json::parse(req.body);
  } catch (...) {
    return json::object();
  }
}

}  // namespace

WebControlApi::WebControlApi(const Config& config, Receiver& receiver, EventBus& events)
    : config_(config), receiver_(receiver), events_(events) {}

void WebControlApi::registerRoutes(httplib::Server& s) {
  // ---- Web UI (statički fajlovi)
  s.set_mount_point("/", config_.webRoot.string());

  // ---- sesija
  s.Get("/api/session", [this](const Request&, Response& res) { sendJson(res, 200, receiver_.session()); });
  s.Post("/api/auth/login", [this](const Request& req, Response& res) {
    auto b = bodyOf(req);
    sendResult(res, receiver_.login(b.value("username", ""), b.value("password", "")));
  });
  s.Post("/api/auth/logout", [this](const Request&, Response& res) {
    sendResult(res, receiver_.logout());
  });

  // ---- kanali, zap, EPG, stanje
  s.Get("/api/channels", [this](const Request&, Response& res) { sendJson(res, 200, receiver_.channels()); });
  s.Post("/api/channels/refresh", [this](const Request&, Response& res) {
    sendResult(res, receiver_.refreshChannels());
  });
  s.Post("/api/zap", [this](const Request& req, Response& res) {
    auto b = bodyOf(req);
    sendResult(res, receiver_.zap(b.value("request_id", 0), b.value("channel_id", "")));
  });
  s.Get("/api/epg", [this](const Request& req, Response& res) {
    sendJson(res, 200, receiver_.epg(req.get_param_value("channel_id")));
  });
  s.Get("/api/status", [this](const Request&, Response& res) { sendJson(res, 200, receiver_.status()); });

  // ---- snimanje
  s.Post("/api/record/start", [this](const Request&, Response& res) { sendResult(res, receiver_.recordStart()); });
  s.Post("/api/record/pause", [this](const Request&, Response& res) { sendResult(res, receiver_.recordPause()); });
  s.Post("/api/record/resume", [this](const Request&, Response& res) { sendResult(res, receiver_.recordResume()); });
  s.Post("/api/record/stop", [this](const Request&, Response& res) { sendResult(res, receiver_.recordStop()); });
  s.Post("/api/record/save", [this](const Request& req, Response& res) {
    auto b = bodyOf(req);
    sendResult(res, receiver_.recordSave(b.value("recording_id", ""), b.value("name", ""), b.value("location", "")));
  });

  // ---- snimci
  s.Get("/api/recordings", [this](const Request&, Response& res) { sendJson(res, 200, receiver_.recordings()); });
  s.Post(R"(/api/recordings/([\w-]+)/play)", [this](const Request& req, Response& res) {
    sendResult(res, receiver_.play(req.matches[1]));
  });
  s.Post(R"(/api/recordings/([\w-]+)/copy)", [this](const Request& req, Response& res) {
    auto b = bodyOf(req);
    sendResult(res, receiver_.copyAsync(b.value("request_id", 0), req.matches[1], b.value("name", ""),
                                        b.value("location", "")));
  });
  s.Post(R"(/api/recordings/([\w-]+)/cut)", [this](const Request& req, Response& res) {
    auto b = bodyOf(req);
    sendResult(res, receiver_.cutAsync(b.value("request_id", 0), req.matches[1], b.value("side", "start"),
                                       b.value("seconds", 0.0)));
  });
  s.Delete(R"(/api/recordings/([\w-]+))", [this](const Request& req, Response& res) {
    sendResult(res, receiver_.remove(req.matches[1]));
  });

  // ---- podešavanja
  s.Get("/api/settings", [this](const Request&, Response& res) { sendJson(res, 200, receiver_.settings()); });
  s.Put("/api/settings", [this](const Request& req, Response& res) {
    auto result = receiver_.updateSettings(bodyOf(req));
    sendJson(res, result.contains("error") ? 400 : 200, result);
  });
  s.Get("/api/storage", [this](const Request&, Response& res) { sendJson(res, 200, receiver_.storageStats()); });

  // ---- zakazivanje
  s.Get("/api/schedule", [this](const Request&, Response& res) { sendJson(res, 200, receiver_.scheduleList()); });
  s.Post("/api/schedule", [this](const Request& req, Response& res) {
    sendResult(res, receiver_.scheduleAdd(bodyOf(req)));
  });
  s.Delete(R"(/api/schedule/([\w-]+))", [this](const Request& req, Response& res) {
    sendResult(res, receiver_.scheduleCancel(req.matches[1]));
  });
  s.Post(R"(/api/schedule/([\w-]+)/extend)", [this](const Request& req, Response& res) {   // REQ-50
    sendResult(res, receiver_.scheduleExtend(req.matches[1], bodyOf(req).value("end", "")));
  });
  s.Post(R"(/api/schedule/([\w-]+)/decision)", [this](const Request& req, Response& res) {
    sendResult(res, receiver_.scheduleDecide(req.matches[1], bodyOf(req).value("action", "")));
  });

  // ---- SSE događaji (Q-42): GET /api/events
  s.Get("/api/events", [this](const Request&, Response& res) {
    int id = events_.subscribe();
    res.set_header("Cache-Control", "no-cache");
    res.set_chunked_content_provider(
        "text/event-stream",
        [this, id](size_t, httplib::DataSink& sink) {
          std::string text;
          if (events_.waitNext(id, text, std::chrono::seconds(15))) {
            if (!sink.write(text.data(), text.size())) return false;
          } else {
            static const std::string ping = ": ping\n\n";      // drži vezu otvorenom
            if (!sink.write(ping.data(), ping.size())) return false;
          }
          return true;
        },
        [this, id](bool) { events_.unsubscribe(id); });
  });
}

}  // namespace o03
