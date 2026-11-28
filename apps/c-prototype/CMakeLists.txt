add_executable(producer_c_bridge_probe bridge_probe.c)
set_target_properties(producer_c_bridge_probe PROPERTIES C_STANDARD 17 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
target_compile_options(producer_c_bridge_probe PRIVATE -Wall -Wextra -Wpedantic -Wstrict-prototypes)
target_link_libraries(producer_c_bridge_probe PRIVATE producer_prototype_bridge)

if(BUILD_TESTING)
    add_executable(producer_c_field_test field_edit.c "${PROJECT_SOURCE_DIR}/tests/c_prototype_field_test.c")
    target_include_directories(producer_c_field_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    set_target_properties(producer_c_field_test PROPERTIES C_STANDARD 17 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
    target_compile_options(producer_c_field_test PRIVATE -Wall -Wextra -Wpedantic -Wstrict-prototypes)
    add_test(NAME c_prototype_composition COMMAND producer_c_field_test)

    add_executable(producer_c_project_test "${PROJECT_SOURCE_DIR}/tests/c_prototype_project_test.c")
    set_target_properties(producer_c_project_test PROPERTIES C_STANDARD 17 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
    target_compile_options(producer_c_project_test PRIVATE -Wall -Wextra -Wpedantic -Wstrict-prototypes)
    target_link_libraries(producer_c_project_test PRIVATE producer_prototype_bridge)
    add_test(NAME c_prototype_project_roundtrip COMMAND "${CMAKE_COMMAND}"
        "-DPROJECT_TEST=$<TARGET_FILE:producer_c_project_test>"
        -P "${PROJECT_SOURCE_DIR}/tests/c_prototype_project_test.cmake")
endif()

option(PRODUCER_C_PROTOTYPE_BUILD_GUI "Build the GLFW and Reskia prototype bundle" ON)
if(NOT PRODUCER_C_PROTOTYPE_BUILD_GUI)
    return()
endif()

set(PRODUCER_C_PROTOTYPE_RESKIA_ROOT "" CACHE PATH "Fixed Reskia source containing skia/capi")
set(PRODUCER_C_PROTOTYPE_RESKIA_LIBRARY "" CACHE FILEPATH "Built Reskia shared library")
option(PRODUCER_C_PROTOTYPE_ENABLE_ANGLE "Enable ANGLE Metal using Reskia's Ganesh GLES API" OFF)
set(PRODUCER_C_PROTOTYPE_ANGLE_HEADERS "" CACHE PATH "ANGLE include directory containing EGL and GLES3")
set(PRODUCER_C_PROTOTYPE_ANGLE_RUNTIME "" CACHE PATH "Fixed ANGLE distribution containing libEGL and libGLESv2")
if(NOT EXISTS "${PRODUCER_C_PROTOTYPE_RESKIA_ROOT}/skia/capi/sk_surfaces.h" OR
   NOT EXISTS "${PRODUCER_C_PROTOTYPE_RESKIA_LIBRARY}")
    message(FATAL_ERROR "Set PRODUCER_C_PROTOTYPE_RESKIA_ROOT and PRODUCER_C_PROTOTYPE_RESKIA_LIBRARY for the GUI, or build the bridge probe with PRODUCER_C_PROTOTYPE_BUILD_GUI=OFF.")
endif()

include(FetchContent)
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()
set(GLFW_BUILD_DOCS OFF CACHE BOOL "Build GLFW documentation")
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "Build GLFW examples")
set(GLFW_BUILD_TESTS OFF CACHE BOOL "Build GLFW tests")
set(GLFW_INSTALL OFF CACHE BOOL "Install GLFW")
FetchContent_Declare(producer_glfw
    URL https://codeload.github.com/glfw/glfw/tar.gz/a74efa0d5628b74adc0426af4c5710e287fa7c2c
    URL_HASH SHA256=7e85e39ade1efdda00734d323a0230b5c938074e9fb2ddbe453bdbb281064d2c
    TLS_VERIFY TRUE)
FetchContent_Declare(producer_clay
    URL https://codeload.github.com/nicbarker/clay/tar.gz/b25a31c1a152915cd7dd6796e6592273e5a10aac
    URL_HASH SHA256=1cba69296adf4efb57dbabc46076f0d50912319ed703d372c655e6a45c47129d
    TLS_VERIFY TRUE
    SOURCE_SUBDIR header-only)
FetchContent_MakeAvailable(producer_glfw producer_clay)

add_library(producer_reskia SHARED IMPORTED)
set_target_properties(producer_reskia PROPERTIES
    IMPORTED_LOCATION "${PRODUCER_C_PROTOTYPE_RESKIA_LIBRARY}"
    INTERFACE_INCLUDE_DIRECTORIES "${PRODUCER_C_PROTOTYPE_RESKIA_ROOT}/skia")

include("${PROJECT_SOURCE_DIR}/cmake/GeneralUserGS.cmake")
producer_generaluser_gs_assets(producer_soundfont producer_soundfont_license)
set(producer_vst3_license "${PROJECT_SOURCE_DIR}/third_party/JUCE/modules/juce_audio_processors_headless/format_types/VST3_SDK/LICENSE.txt")
set(producer_clay_license "${producer_clay_SOURCE_DIR}/LICENSE.md")
set_source_files_properties("${producer_soundfont}" "${producer_soundfont_license}" PROPERTIES
    MACOSX_PACKAGE_LOCATION "Resources/SoundFonts")
set_source_files_properties("${producer_vst3_license}" PROPERTIES MACOSX_PACKAGE_LOCATION "Resources/VST3-SDK")
set_source_files_properties("${producer_clay_license}" PROPERTIES MACOSX_PACKAGE_LOCATION "Resources/Clay")

add_executable(producer_c_prototype MACOSX_BUNDLE main.c layout.c raster.c angle.c field_edit.c script_view.c instrument_panel.c
    macos_window.m macos_text_input.m macos_hal.c
    "${producer_soundfont}" "${producer_soundfont_license}" "${producer_vst3_license}" "${producer_clay_license}")
set_target_properties(producer_c_prototype PROPERTIES
    OUTPUT_NAME "Producer C Prototype"
    MACOSX_BUNDLE_GUI_IDENTIFIER "org.producer-reconstruction.c-prototype"
    MACOSX_BUNDLE_BUNDLE_NAME "Producer C Prototype"
    C_STANDARD 17 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
set_source_files_properties(macos_window.m macos_text_input.m PROPERTIES COMPILE_OPTIONS -fobjc-arc)
target_compile_options(producer_c_prototype PRIVATE
    $<$<COMPILE_LANGUAGE:C>:-Wall;-Wextra;-Wpedantic;-Wstrict-prototypes>)
target_include_directories(producer_c_prototype SYSTEM PRIVATE "${producer_clay_SOURCE_DIR}")
target_link_libraries(producer_c_prototype PRIVATE producer_prototype_bridge glfw producer_reskia
    "-framework AppKit" "-framework QuartzCore" "-framework CoreGraphics" "-framework CoreText" "-framework CoreAudio")
target_compile_definitions(producer_c_prototype PRIVATE PRODUCER_C_PROTOTYPE_GLES=$<BOOL:${PRODUCER_C_PROTOTYPE_ENABLE_ANGLE}>)
set_target_properties(producer_c_prototype PROPERTIES
    BUILD_WITH_INSTALL_RPATH ON
    INSTALL_RPATH "@executable_path/../Frameworks")

find_program(producer_c_codesign codesign REQUIRED)
set(producer_c_frameworks "$<TARGET_BUNDLE_CONTENT_DIR:producer_c_prototype>/Frameworks")
set(producer_c_runtime "$<TARGET_FILE:producer_prototype_bridge>" "${PRODUCER_C_PROTOTYPE_RESKIA_LIBRARY}")
set(producer_c_runtime_names "$<TARGET_FILE_NAME:producer_prototype_bridge>" "libreskia.dylib")

if(PRODUCER_C_PROTOTYPE_ENABLE_ANGLE)
    if(NOT EXISTS "${PRODUCER_C_PROTOTYPE_ANGLE_HEADERS}/EGL/eglext_angle.h")
        message(FATAL_ERROR "Set PRODUCER_C_PROTOTYPE_ANGLE_HEADERS to the fixed ANGLE include directory.")
    endif()
    target_include_directories(producer_c_prototype SYSTEM PRIVATE "${PRODUCER_C_PROTOTYPE_ANGLE_HEADERS}")
    foreach(angle_library IN ITEMS libEGL.dylib libGLESv2.dylib)
        set(angle_path "${PRODUCER_C_PROTOTYPE_ANGLE_RUNTIME}/${angle_library}")
        if(NOT EXISTS "${angle_path}")
            message(FATAL_ERROR "Set PRODUCER_C_PROTOTYPE_ANGLE_RUNTIME to the fixed ANGLE runtime directory containing ${angle_library}.")
        endif()
        list(APPEND producer_c_runtime "${angle_path}")
        list(APPEND producer_c_runtime_names "${angle_library}")
        set_property(TARGET producer_c_prototype APPEND PROPERTY LINK_DEPENDS "${angle_path}")
    endforeach()
endif()

add_custom_command(TARGET producer_c_prototype POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${producer_c_frameworks}"
    COMMAND "${CMAKE_COMMAND}" -E rm -f "${producer_c_frameworks}/libEGL.dylib" "${producer_c_frameworks}/libGLESv2.dylib"
    VERBATIM)
foreach(runtime runtime_name IN ZIP_LISTS producer_c_runtime producer_c_runtime_names)
    add_custom_command(TARGET producer_c_prototype POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy "${runtime}" "${producer_c_frameworks}/${runtime_name}"
        COMMAND "${producer_c_codesign}" --force --sign - "${producer_c_frameworks}/${runtime_name}"
        VERBATIM)
endforeach()
add_custom_command(TARGET producer_c_prototype POST_BUILD
    COMMAND "${producer_c_codesign}" --force --sign - "$<TARGET_BUNDLE_DIR:producer_c_prototype>"
    VERBATIM)
