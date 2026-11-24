cmake_minimum_required(VERSION 3.22)
project(ProducerAuthoring VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT "cxx_std_20" IN_LIST CMAKE_CXX_COMPILE_FEATURES)
  message(FATAL_ERROR "The new product requires a compiler with C++20 support.")
endif()

include(cmake/ProducerWarnings.cmake)
include(CTest)
option(PRODUCER_BUILD_DESKTOP "Build the JUCE desktop application" ON)

if(PRODUCER_BUILD_DESKTOP)
  if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/JUCE/CMakeLists.txt")
    message(FATAL_ERROR "JUCE is missing. Run: git submodule update --init --recursive")
  endif()
  add_subdirectory(third_party/JUCE EXCLUDE_FROM_ALL)
endif()

add_subdirectory(modules/music)
add_subdirectory(modules/formats)
add_subdirectory(modules/project)
add_subdirectory(modules/engine)

if(PRODUCER_BUILD_DESKTOP)
  add_subdirectory(apps/desktop)
endif()

if(BUILD_TESTING)
  add_subdirectory(tests)
endif()
