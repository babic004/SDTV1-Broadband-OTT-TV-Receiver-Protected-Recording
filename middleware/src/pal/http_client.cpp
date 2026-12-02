#include "pal/http_client.h"

#include <curl/curl.h>

#include <algorithm>
#include <cctype>

namespace o03 {
namespace {

size_t onBody(char* data, size_t size, size_t count, void* user) {
  static_cast<std::string*>(user)->append(data, size * count);
  return size * count;
}

size_t onHeader(char* data, size_t size, size_t count, void* user) {
  std::string line(data, size * count);
  auto colon = line.find(':');
  if (colon != std::string::npos) {
    std::string name = line.substr(0, colon);
    std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) { return std::tolower(c); });
    std::string value = line.substr(colon + 1);
    value.erase(0, value.find_first_not_of(" \t"));
    value.erase(value.find_last_not_of(" \r\n\t") + 1);
    (*static_cast<std::map<std::string, std::string>*>(user))[name] = value;
  }
  return size * count;
}

}  // namespace

void HttpClient::globalInit() { curl_global_init(CURL_GLOBAL_DEFAULT); }

HttpResponse HttpClient::get(const std::string& url, const std::string& bearerToken, int timeoutMs) const {
  return perform(url, nullptr, bearerToken, timeoutMs);
}

HttpResponse HttpClient::postJson(const std::string& url, const std::string& jsonBody,
                                  const std::string& bearerToken) const {
  return perform(url, &jsonBody, bearerToken);
}

HttpResponse HttpClient::perform(const std::string& url, const std::string* postBody,
                                 const std::string& bearerToken, int timeoutMs) const {
  long timeout = long(timeoutMs > 0 ? timeoutMs : timeoutMs_);
  HttpResponse response;
  CURL* curl = curl_easy_init();
  if (!curl) {
    response.error = "curl_easy_init";
    return response;
  }
  struct curl_slist* headers = nullptr;
  if (!bearerToken.empty()) headers = curl_slist_append(headers, ("Authorization: Bearer " + bearerToken).c_str());
  if (postBody) headers = curl_slist_append(headers, "Content-Type: application/json");

  curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
  curl_easy_setopt(curl, CURLOPT_TIMEOUT_MS, timeout);
  curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT_MS, timeout);
  curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);          // bezbedno u više niti
  curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, onBody);
  curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response.body);
  curl_easy_setopt(curl, CURLOPT_HEADERFUNCTION, onHeader);
  curl_easy_setopt(curl, CURLOPT_HEADERDATA, &response.headers);
  if (headers) curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
  if (postBody) {
    curl_easy_setopt(curl, CURLOPT_POST, 1L);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, postBody->c_str());
    curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, long(postBody->size()));
  }

  CURLcode code = curl_easy_perform(curl);
  if (code == CURLE_OK) {
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &response.status);
  } else {
    response.status = 0;
    response.error = curl_easy_strerror(code);
  }
  if (headers) curl_slist_free_all(headers);
  curl_easy_cleanup(curl);
  return response;
}

}  // namespace o03
