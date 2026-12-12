#include "base62.hpp"

#include <algorithm>
#include <stdexcept>

namespace base62 {

namespace {
constexpr char kAlphabet[] =
    "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
constexpr std::uint64_t kBase = 62;
// 62^10 is about 8.4e17, which still fits in a signed 64-bit database BIGINT.
constexpr std::size_t kMaxLength = 10;
}  // namespace

std::string encode(std::uint64_t id) {
  if (id == 0) return "0";
  std::string out;
  while (id > 0) {
    out.push_back(kAlphabet[id % kBase]);
    id /= kBase;
  }
  std::reverse(out.begin(), out.end());
  return out;
}

std::uint64_t decode(const std::string& code) {
  if (code.empty() || code.size() > kMaxLength) {
    throw std::invalid_argument("invalid code length");
  }
  std::uint64_t value = 0;
  for (char c : code) {
    std::uint64_t digit;
    if (c >= '0' && c <= '9') {
      digit = static_cast<std::uint64_t>(c - '0');
    } else if (c >= 'A' && c <= 'Z') {
      digit = static_cast<std::uint64_t>(c - 'A') + 10;
    } else if (c >= 'a' && c <= 'z') {
      digit = static_cast<std::uint64_t>(c - 'a') + 36;
    } else {
      throw std::invalid_argument("invalid character in code");
    }
    value = value * kBase + digit;
  }
  return value;
}

}  // namespace base62
