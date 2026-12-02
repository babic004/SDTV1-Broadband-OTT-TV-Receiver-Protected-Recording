// I_HttpClient — tanak omotač oko libcurl-a (glue sloj, TR-SW-05).
#pragma once
#include <map>
#include <string>

namespace o03 {

struct HttpResponse {
  long status = 0;                          // 0 = mrežna greška / timeout
  std::string body;
  std::map<std::string, std::string> headers;  // imena zaglavlja malim slovima
  std::string error;                        // opis mrežne greške

  bool ok() const { return status >= 200 && status < 300; }
  bool networkError() const { return status == 0; }
  std::string header(const std::string& lowerName) const {
    auto it = headers.find(lowerName);
    return it == headers.end() ? "" : it->second;
  }
};

class HttpClient {
 public:
  explicit HttpClient(int timeoutMs) : timeoutMs_(timeoutMs) {}
  static void globalInit();   // jednom, na početku programa

  // timeoutMs > 0: istek samo za ovaj zahtev (npr. kraći za video segment kod adaptive streaming-a).
  HttpResponse get(const std::string& url, const std::string& bearerToken = "", int timeoutMs = 0) const;
  HttpResponse postJson(const std::string& url, const std::string& jsonBody, const std::string& bearerToken = "") const;

 private:
  HttpResponse perform(const std::string& url, const std::string* postBody, const std::string& bearerToken,
                       int timeoutMs = 0) const;
  int timeoutMs_;
};

}  // namespace o03
