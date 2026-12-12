cmake_minimum_required(VERSION 3.16)
project(url_shortener LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

# ---------- our code ----------
add_library(base62 src/base62.cpp)
target_include_directories(base62 PUBLIC include)
target_compile_options(base62 PRIVATE -Wall -Wextra)

# ---------- tests (GoogleTest is downloaded automatically) ----------
include(FetchContent)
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
