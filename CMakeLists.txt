cmake_minimum_required(VERSION 3.16)

project(Backtester LANGUAGES CXX)

option(BUILD_TESTS "Build tests" OFF)
option(BUILD_EXAMPLES "Build example apps" OFF)
option(BUILD_PYSTRATEGY "Build the Python strategy bridge" OFF)
option(BUILD_REALTIME "Build realtime app(s)" OFF)
option(BUILD_ALL "Turn on tests, examples, pystrategy, realtime" ON)

if (NOT BUILD_TESTS AND
    NOT BUILD_EXAMPLES AND
    NOT BUILD_PYSTRATEGY AND
    NOT BUILD_REALTIME AND
    NOT BUILD_ALL)
  set(BUILD_ALL ON)
endif()

if (BUILD_ALL)
  set(BUILD_TESTS ON CACHE BOOL "" FORCE)
  set(BUILD_EXAMPLES ON CACHE BOOL "" FORCE)
  set(BUILD_PYSTRATEGY ON CACHE BOOL "" FORCE)
  set(BUILD_REALTIME ON CACHE BOOL "" FORCE)
endif()

message(STATUS "BUILD_TESTS is ${BUILD_TESTS}")
message(STATUS "BUILD_EXAMPLES is ${BUILD_EXAMPLES}")
message(STATUS "BUILD_PYSTRATEGY is ${BUILD_PYSTRATEGY}")
message(STATUS "BUILD_REALTIME is ${BUILD_REALTIME}")
message(STATUS "BUILD_ALL is ${BUILD_ALL}")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/python/CRPTBacktest)

# Prefer target_compile_options/target_compile_definitions, but keeping your flags:
set(CMAKE_CXX_FLAGS_DEBUG "-g -O0 -Wall")
set(CMAKE_CXX_FLAGS_RELEASE "-O3")

include(FetchContent)

# ---------------------------
# Boost / Threads (robust)
# ---------------------------
# Avoid Conda BoostConfig.cmake / boost_find_component issues by using FindBoost module
set(Boost_NO_BOOST_CMAKE ON)
set(Boost_USE_MULTITHREADED ON)

find_package(Threads REQUIRED)
find_package(Boost REQUIRED COMPONENTS system thread)

# ---------------------------
# ClickHouse (only if needed)
# ---------------------------
if (BUILD_EXAMPLES OR BUILD_TESTS)
  FetchContent_Declare(
    clickhouse
    GIT_REPOSITORY https://github.com/ClickHouse/clickhouse-cpp.git
    GIT_SHALLOW TRUE
  )
  FetchContent_MakeAvailable(clickhouse)
endif()

# ---------------------------
# websocketpp (headers only)
# ---------------------------
FetchContent_Declare(
  websocketpp
  GIT_REPOSITORY https://github.com/zaphoyd/websocketpp.git
  GIT_TAG 0.8.2
)


FetchContent_GetProperties(websocketpp)
if (NOT websocketpp_POPULATED)
  FetchContent_Populate(websocketpp)
endif()

add_library(websocketpp_headers INTERFACE)
target_include_directories(websocketpp_headers INTERFACE "${websocketpp_SOURCE_DIR}")

# If you use asio_no_tls config, you typically need Boost + Threads:
target_link_libraries(websocketpp_headers INTERFACE Boost::system Boost::thread Threads::Threads)

#----------------------------
# rapidjson
#----------------------------
FetchContent_Declare(
  rapidjson
  GIT_REPOSITORY https://github.com/Tencent/rapidjson.git
  # Use a commit that includes the fix; this one is commonly referenced by packagers:
  GIT_TAG 3b2441b8
)

# RapidJSON is header-only, so don’t add_subdirectory / MakeAvailable
FetchContent_GetProperties(rapidjson)
if (NOT rapidjson_POPULATED)
  FetchContent_Populate(rapidjson)
endif()

add_library(rapidjson_headers INTERFACE)
target_include_directories(rapidjson_headers SYSTEM INTERFACE "${rapidjson_SOURCE_DIR}/include")

# ---------------------------
# Executables
# ---------------------------
if (BUILD_EXAMPLES)
  add_executable(PnDQuoter src/examples/pnd_quoter.cpp)
  target_link_libraries(PnDQuoter PUBLIC clickhouse-cpp-lib)
  set_property(TARGET PnDQuoter PROPERTY CXX_STANDARD 20)
endif()

#if (BUILD_REALTIME)
  add_executable(RealTimeExchange src/real_time/main.cpp)
  target_link_libraries(RealTimeExchange PRIVATE websocketpp_headers rapidjson_headers)
  set_property(TARGET RealTimeExchange PROPERTY CXX_STANDARD 20)
#endif()

# ---------------------------
# Tests
# ---------------------------
if (BUILD_TESTS)
  find_package(GTest REQUIRED)
  enable_testing()
  add_executable(Tests tests/tests.cpp)
  target_link_libraries(Tests PUBLIC GTest::gtest clickhouse-cpp-lib)
  set_property(TARGET Tests PROPERTY CXX_STANDARD 20)
endif()

# ---------------------------
# PyStrategy
# ---------------------------
if (BUILD_PYSTRATEGY)
  FetchContent_Declare(
    pybind11
    GIT_REPOSITORY https://github.com/pybind/pybind11.git
  )
  FetchContent_MakeAvailable(pybind11)
  pybind11_add_module(python_simulator src/convenience/python_simulator.cpp)
  set_property(TARGET python_simulator PROPERTY CXX_STANDARD 20)
endif()
