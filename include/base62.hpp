#pragma once
#include <cstdint>
#include <string>

namespace base62 {

// 0 -> "0", 61 -> "z", 62 -> "10"
std::string encode(std::uint64_t id);

// Reverse of encode. Throws std::invalid_argument for an empty string,
// a string longer than 10 characters, or any character outside 0-9 A-Z a-z.
std::uint64_t decode(const std::string& code);

}  // namespace base62
