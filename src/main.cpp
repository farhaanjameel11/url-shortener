#include <httplib.h>

#include <chrono>
#include <cstdlib>
#include <iostream>
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <string>
#include <thread>

#include "base62.hpp"
#include "storage.hpp"

using json = nlohmann::json;

static std::string env_or(const char* name, const std::string& fallback) {
  const char* value = std::getenv(name);
  return (value && *value) ? std::string(value) : fallback;
}

static bool looks_like_url(const std::string& url) {
  const bool has_scheme =
      url.rfind("http://", 0) == 0 || url.rfind("https://", 0) == 0;
  return has_scheme && url.size() <= 2048;
}

static void send_json(httplib::Response& res, int status, const json& body) {
  res.status = status;
  res.set_content(body.dump(), "application/json");
}

int main() {
  const std::string db_url = env_or("DATABASE_URL", "");
  const std::string base_url = env_or("BASE_URL", "http://localhost:8080");
  const int port = std::stoi(env_or("PORT", "8080"));

  if (db_url.empty()) {
    std::cerr << "DATABASE_URL is not set\n";
    return 1;
  }

  Storage storage(db_url);

  // The database container may need a few seconds to start: retry.
  bool ready = false;
  for (int attempt = 1; attempt <= 30 && !ready; ++attempt) {
    try {
      storage.init_schema();
      ready = true;
    } catch (const std::exception& e) {
      std::cerr << "waiting for database (" << attempt << "/30): " << e.what()
                << "\n";
      std::this_thread::sleep_for(std::chrono::seconds(1));
    }
  }
  if (!ready) {
    std::cerr << "could not connect to the database, exiting\n";
    return 1;
  }

  httplib::Server svr;

  // One log line per request, written to stdout (Docker collects it).
  svr.set_logger([](const httplib::Request& req, const httplib::Response& res) {
    std::cout << req.method << " " << req.path << " -> " << res.status << std::endl;
  });

  // Any uncaught exception becomes a clean 500 instead of a crash.
  svr.set_exception_handler([](const httplib::Request&, httplib::Response& res,
                               std::exception_ptr) {
    send_json(res, 500, {{"error", "internal server error"}});
  });

  // GET /health  (registered before the catch-all redirect route)
  svr.Get("/health", [&](const httplib::Request&, httplib::Response& res) {
    if (storage.ping()) {
      send_json(res, 200, {{"status", "ok"}});
    } else {
      send_json(res, 503, {{"status", "database unavailable"}});
    }
  });

  // POST /shorten   body: {"url": "https://example.com/very/long"}
  svr.Post("/shorten", [&](const httplib::Request& req, httplib::Response& res) {
    json body = json::parse(req.body, nullptr, /*allow_exceptions=*/false);
    if (body.is_discarded() || !body.is_object() || !body.contains("url") ||
        !body["url"].is_string()) {
      send_json(res, 400, {{"error", "send JSON like {\"url\": \"https://...\"}"}});
      return;
    }
    const std::string long_url = body["url"].get<std::string>();
    if (!looks_like_url(long_url)) {
      send_json(res, 400, {{"error", "url must start with http:// or https://"}});
      return;
    }
    const std::string code = base62::encode(storage.insert(long_url));
    send_json(res, 201, {{"code", code}, {"short_url", base_url + "/" + code}});
  });

  // GET /<code>  -> 302 redirect
  svr.Get(R"(/([0-9A-Za-z]+))",
          [&](const httplib::Request& req, httplib::Response& res) {
            std::uint64_t id = 0;
            try {
              id = base62::decode(req.matches[1]);
            } catch (const std::invalid_argument&) {
              send_json(res, 404, {{"error", "not found"}});
              return;
            }
            const auto target = storage.visit(id);
            if (!target) {
              send_json(res, 404, {{"error", "not found"}});
              return;
            }
            res.set_redirect(*target, 302);
          });

  std::cout << "listening on port " << port << std::endl;
  if (!svr.listen("0.0.0.0", port)) {
    std::cerr << "failed to listen on port " << port << "\n";
    return 1;
  }
  return 0;
}
