# O03 — C/C++17 lokalni middleware prijemnika (Grupa 7)
# Build:  cmake -S middleware -B build -G Ninja && cmake --build build && ctest --test-dir build
cmake_minimum_required(VERSION 3.22)
project(o03_receiver CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()
add_compile_options(-Wall -Wextra)

find_package(Threads REQUIRED)
find_package(PkgConfig REQUIRED)
# Ubuntu paket cpp-httplib nema CMake config, pa se uključuje preko pkg-config (interfaces.md Sek. 4).
pkg_check_modules(HTTPLIB REQUIRED IMPORTED_TARGET cpp-httplib)
find_package(CURL REQUIRED)
find_package(nlohmann_json 3.10 REQUIRED)
# Ubuntu-ova deljena cpp-httplib biblioteka je prevedena sa OpenSSL-om, a pkg-config to ne navodi.
find_package(OpenSSL REQUIRED)

# Sva logika je u biblioteci, da bi je koristili i program i jedinični testovi.
add_library(o03_core STATIC
  src/util/log.cpp
  src/util/config.cpp
  src/util/files.cpp
  src/util/mp4.cpp
  src/pal/system_crypto_pal.cpp
  src/pal/storage_pal.cpp
  src/pal/http_client.cpp
  src/mw/event_bus.cpp
  src/mw/ott_client.cpp
  src/mw/setup.cpp
  src/mw/service_control.cpp
  src/mw/epg_control.cpp
  src/mw/abr_controller.cpp
  src/mw/live_receiver.cpp
  src/mw/pvr_control.cpp
  src/mw/reminder.cpp
  src/mw/receiver.cpp
  src/api/web_control_api.cpp
  src/api/local_media_stream.cpp
)
target_include_directories(o03_core PUBLIC src)
target_link_libraries(o03_core PUBLIC
  PkgConfig::HTTPLIB OpenSSL::SSL OpenSSL::Crypto CURL::libcurl nlohmann_json::nlohmann_json Threads::Threads)

add_executable(o03_receiver src/main.cpp)
target_link_libraries(o03_receiver PRIVATE o03_core)

# ---- jedinični testovi (GoogleTest + CTest)
find_package(GTest)
if(GTest_FOUND)
  enable_testing()
  add_executable(o03_tests
    tests/test_mp4.cpp
    tests/test_crypto.cpp
    tests/test_storage.cpp
    tests/test_pvr_naming.cpp
    tests/test_abr.cpp
  )
  target_link_libraries(o03_tests PRIVATE o03_core GTest::gtest_main)
  include(GoogleTest)
  gtest_discover_tests(o03_tests)
endif()
