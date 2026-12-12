#include <gtest/gtest.h>

#include <stdexcept>

#include "base62.hpp"

TEST(Base62, EncodesKnownValues) {
  EXPECT_EQ(base62::encode(0), "0");
  EXPECT_EQ(base62::encode(9), "9");
  EXPECT_EQ(base62::encode(10), "A");
  EXPECT_EQ(base62::encode(61), "z");
  EXPECT_EQ(base62::encode(62), "11");
}

TEST(Base62, DecodesKnownValues) {
  EXPECT_EQ(base62::decode("0"), 0u);
  EXPECT_EQ(base62::decode("z"), 61u);
  EXPECT_EQ(base62::decode("10"), 62u);
}

TEST(Base62, RoundTrip) {
  for (std::uint64_t id : {1ULL, 7ULL, 61ULL, 62ULL, 12345ULL, 987654321ULL,
                           123456789012345ULL}) {
    EXPECT_EQ(base62::decode(base62::encode(id)), id);
  }
}

TEST(Base62, RejectsBadInput) {
  EXPECT_THROW(base62::decode(""), std::invalid_argument);
  EXPECT_THROW(base62::decode("ab-c"), std::invalid_argument);
  EXPECT_THROW(base62::decode("abcdefghijk"), std::invalid_argument);  // 11 chars
}
