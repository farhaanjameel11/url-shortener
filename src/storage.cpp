#include "storage.hpp"

#include <pqxx/pqxx>

Storage::Storage(std::string connection_string)
    : conn_str_(std::move(connection_string)) {}

void Storage::init_schema() {
  pqxx::connection conn(conn_str_);
  pqxx::work tx(conn);
  tx.exec(
      "CREATE TABLE IF NOT EXISTS urls ("
      "  id         BIGSERIAL PRIMARY KEY,"
      "  long_url   TEXT        NOT NULL,"
      "  clicks     INTEGER     NOT NULL DEFAULT 0,"
      "  created_at TIMESTAMPTZ NOT NULL DEFAULT NOW()"
      ")");
  tx.commit();
}

std::uint64_t Storage::insert(const std::string& long_url) {
  pqxx::connection conn(conn_str_);
  pqxx::work tx(conn);
  pqxx::row row = tx.exec_params1(
      "INSERT INTO urls (long_url) VALUES ($1) RETURNING id", long_url);
  tx.commit();
  return row[0].as<std::uint64_t>();
}

std::optional<std::string> Storage::visit(std::uint64_t id) {
  pqxx::connection conn(conn_str_);
  pqxx::work tx(conn);
  pqxx::result res = tx.exec_params(
      "UPDATE urls SET clicks = clicks + 1 WHERE id = $1 RETURNING long_url", id);
  tx.commit();
  if (res.empty()) return std::nullopt;
  return res[0][0].as<std::string>();
}

bool Storage::ping() {
  try {
    pqxx::connection conn(conn_str_);
    pqxx::work tx(conn);
    tx.exec1("SELECT 1");
    return true;
  } catch (const std::exception&) {
    return false;
  }
}
