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
option(PRODUCER_BUILD_DESKTOP "Build the macOS desktop application" ${APPLE})
option(PRODUCER_BUILD_RUST_PROTOTYPE "Build the Rust desktop prototype" OFF)
option(PRODUCER_BUILD_C_PROTOTYPE "Build the macOS C desktop prototype" OFF)

if(PRODUCER_BUILD_C_PROTOTYPE AND NOT APPLE)
  message(FATAL_ERROR "The C desktop prototype currently requires macOS.")
endif()

if(PRODUCER_BUILD_DESKTOP AND NOT APPLE)
  message(FATAL_ERROR "The desktop application requires macOS. Set PRODUCER_BUILD_DESKTOP=OFF to build the core libraries.")
endif()

if(PRODUCER_BUILD_C_PROTOTYPE)
  enable_language(OBJC)
endif()

if(PRODUCER_BUILD_DESKTOP)
  enable_language(OBJCXX)
endif()

if(PRODUCER_BUILD_RUST_PROTOTYPE OR PRODUCER_BUILD_C_PROTOTYPE)
  set(CMAKE_POSITION_INDEPENDENT_CODE ON)
  if(APPLE)
    enable_language(OBJCXX)
  endif()
endif()

if(PRODUCER_BUILD_DESKTOP OR PRODUCER_BUILD_RUST_PROTOTYPE OR PRODUCER_BUILD_C_PROTOTYPE)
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

if(PRODUCER_BUILD_RUST_PROTOTYPE OR PRODUCER_BUILD_C_PROTOTYPE)
  add_subdirectory(apps/prototype-bridge)
endif()

if(PRODUCER_BUILD_RUST_PROTOTYPE)
  add_subdirectory(apps/rust-prototype)
endif()

if(PRODUCER_BUILD_C_PROTOTYPE)
  add_subdirectory(apps/c-prototype)
endif()

if(BUILD_TESTING)
  add_subdirectory(tests)
endif()
