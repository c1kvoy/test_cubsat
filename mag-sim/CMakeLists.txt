cmake_minimum_required(VERSION 3.14)
project(mag_sim LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)

find_package(nlohmann_json CONFIG REQUIRED)

include(FetchContent)
FetchContent_Declare(httplib
  GIT_REPOSITORY https://github.com/yhirose/cpp-httplib.git
  GIT_TAG v0.15.3)
FetchContent_MakeAvailable(httplib)

add_executable(mag_sim src/main.cpp)

target_link_libraries(mag_sim
  PRIVATE
    httplib::httplib
    nlohmann_json::nlohmann_json
)