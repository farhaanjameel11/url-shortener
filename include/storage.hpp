#pragma once
#include <cstdint>
#include <optional>
#include <string>

// All database code lives here. A new connection is opened per call, which is
// simple and thread-safe (a connection pool would be the next improvement).
class Storage {
 public:
  explicit Storage(std::string connection_string);

  void init_schema();                                  // CREATE TABLE IF NOT EXISTS
  std::uint64_t insert(const std::string& long_url);   // returns the new row id
  std::optional<std::string> visit(std::uint64_t id);  // +1 click, returns long url
  bool ping();                                         // is the database reachable?

 private:
  std::string conn_str_;
};
