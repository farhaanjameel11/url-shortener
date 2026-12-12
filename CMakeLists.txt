cmake_minimum_required(VERSION 3.16)
project(url_shortener LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

option(BUILD_TESTS "Build unit tests" ON)

# ---------- third-party libraries (downloaded at configure time) ----------
include(FetchContent)

FetchContent_Declare(httplib
  GIT_REPOSITORY https://github.com/yhirose/cpp-httplib.git
  GIT_TAG        v0.15.3
  GIT_SHALLOW    TRUE)

FetchContent_Declare(json
  GIT_REPOSITORY https://github.com/nlohmann/json.git
  GIT_TAG        v3.11.3
  GIT_SHALLOW    TRUE)

FetchContent_MakeAvailable(httplib json)

# PostgreSQL C++ client, installed from apt (libpqxx-dev)
find_package(PkgConfig REQUIRED)
pkg_check_modules(PQXX REQUIRED IMPORTED_TARGET libpqxx)

# ---------- our code ----------
add_library(base62 src/base62.cpp)
target_include_directories(base62 PUBLIC include)
target_compile_options(base62 PRIVATE -Wall -Wextra)

add_library(storage src/storage.cpp)
target_include_directories(storage PUBLIC include)
target_link_libraries(storage PUBLIC PkgConfig::PQXX)
target_compile_options(storage PRIVATE -Wall -Wextra)

add_executable(url_shortener src/main.cpp)
target_link_libraries(url_shortener PRIVATE
  base62 storage httplib::httplib nlohmann_json::nlohmann_json)
target_compile_options(url_shortener PRIVATE -Wall -Wextra)

# ---------- tests ----------
if(BUILD_TESTS)
  FetchContent_Declare(googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.14.0
    GIT_SHALLOW    TRUE)
  FetchContent_MakeAvailable(googletest)

  enable_testing()
  add_executable(base62_test tests/base62_test.cpp)
  target_link_libraries(base62_test PRIVATE base62 GTest::gtest_main)

  include(GoogleTest)
  gtest_discover_tests(base62_test)
endif()
