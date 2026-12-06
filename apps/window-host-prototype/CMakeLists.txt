cmake_minimum_required(VERSION 3.24)
project(window_host_prototype LANGUAGES C)

include(CTest)
set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(BUILD_TESTING)
    add_executable(window_host_tests window_host.c tests.c)
    target_include_directories(window_host_tests PRIVATE include)
    add_test(NAME window_host_lifecycle COMMAND window_host_tests)
endif()

if(APPLE)
    enable_language(OBJC)
    find_library(APPKIT AppKit REQUIRED)
    find_library(FOUNDATION Foundation REQUIRED)

    add_library(windowhost STATIC window_host.c macos.m)
    target_include_directories(windowhost PUBLIC include)
    target_compile_options(windowhost PRIVATE $<$<COMPILE_LANGUAGE:OBJC>:-fobjc-arc>)
    target_link_libraries(windowhost PRIVATE "${APPKIT}" "${FOUNDATION}")

    add_executable(window_host_demo MACOSX_BUNDLE demo.m)
    target_link_libraries(window_host_demo PRIVATE windowhost "${APPKIT}" "${FOUNDATION}")
    target_compile_options(window_host_demo PRIVATE -fobjc-arc)
    set_target_properties(window_host_demo PROPERTIES
        OUTPUT_NAME "Window Host Prototype"
        MACOSX_BUNDLE_GUI_IDENTIFIER "org.producer-reconstruction.window-host-prototype")

    if(BUILD_TESTING)
        add_executable(window_host_macos_smoke macos_smoke.m)
        target_link_libraries(window_host_macos_smoke PRIVATE windowhost "${APPKIT}" "${FOUNDATION}")
        target_compile_options(window_host_macos_smoke PRIVATE -fobjc-arc)
    endif()
endif()
