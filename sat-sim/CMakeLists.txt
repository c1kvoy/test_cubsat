cmake_minimum_required(VERSION 3.14)
project(sat_sim LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)

# Подтягиваем библиотеки
find_package(nlohmann_json CONFIG REQUIRED)

include(FetchContent)
FetchContent_Declare(httplib
  GIT_REPOSITORY https://github.com/yhirose/cpp-httplib.git
  GIT_TAG v0.15.3)
FetchContent_MakeAvailable(httplib)

# Fetch SGP4 library
FetchContent_Declare(sgp4
  GIT_REPOSITORY https://github.com/dnwrnr/sgp4.git
  GIT_TAG master)
FetchContent_MakeAvailable(sgp4)

# Include SGP4 headers
include_directories(${sgp4_SOURCE_DIR}/libsgp4)

add_executable(sat_sim src/main.cpp src/sgp4_wrapper.cpp)

target_link_libraries(sat_sim
  PRIVATE
    httplib::httplib
    nlohmann_json::nlohmann_json
    sgp4
)