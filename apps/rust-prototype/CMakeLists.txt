find_program(producer_cargo cargo REQUIRED)

set(playback_sources "${CMAKE_CURRENT_SOURCE_DIR}/../desktop/src/playback")
set(editor_sources "${CMAKE_CURRENT_SOURCE_DIR}/../desktop/src/editors")
add_library(producer_prototype_bridge SHARED
    bridge.cpp
    plugin_project.cpp
    "${editor_sources}/BandInstruments.cpp"
    "${playback_sources}/AudioExport.cpp"
    "${playback_sources}/DlsPlayback.cpp"
    "${playback_sources}/MidiPerformanceCapture.cpp"
    "${playback_sources}/PluginRack.cpp"
    "${playback_sources}/ScriptTrackPlayback.cpp"
    "${playback_sources}/SegmentPlayback.cpp"
    "${playback_sources}/SoundFontPlayback.cpp"
    "${playback_sources}/StylePlayback.cpp"
    "${playback_sources}/StylePlayer.cpp"
    "${playback_sources}/WaveCapture.cpp"
    "${playback_sources}/WavePlayback.cpp")
target_include_directories(producer_prototype_bridge PRIVATE "${playback_sources}" "${editor_sources}")
target_link_libraries(producer_prototype_bridge PRIVATE
    producer_project producer_engine producer_warnings juce::juce_events juce::juce_audio_processors
    juce::juce_gui_basics)
target_compile_definitions(producer_prototype_bridge PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_PLUGINHOST_AU=1)

set(cargo_directory "${CMAKE_CURRENT_BINARY_DIR}/cargo")
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    set(cargo_profile debug)
else()
    set(cargo_profile release)
    set(cargo_profile_arguments --release)
endif()

set(bundle_contents "${CMAKE_CURRENT_BINARY_DIR}/Producer Rust Prototype.app/Contents")
include("${PROJECT_SOURCE_DIR}/cmake/GeneralUserGS.cmake")
producer_generaluser_gs_assets(producer_soundfont producer_soundfont_license)
set(producer_vst3_license
    "${PROJECT_SOURCE_DIR}/third_party/JUCE/modules/juce_audio_processors_headless/format_types/VST3_SDK/LICENSE.txt")

add_custom_target(producer_rust_prototype ALL
    COMMAND "${CMAKE_COMMAND}" -E env
        "PRODUCER_PROTOTYPE_NATIVE_DIR=$<TARGET_FILE_DIR:producer_prototype_bridge>"
        "MACOSX_DEPLOYMENT_TARGET=${CMAKE_OSX_DEPLOYMENT_TARGET}"
        "${producer_cargo}" build --locked ${cargo_profile_arguments}
        --manifest-path "${CMAKE_CURRENT_SOURCE_DIR}/Cargo.toml" --target-dir "${cargo_directory}"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different "$<TARGET_FILE:producer_prototype_bridge>"
        "${cargo_directory}/${cargo_profile}/$<TARGET_FILE_NAME:producer_prototype_bridge>"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${bundle_contents}/MacOS"
        "${bundle_contents}/Resources/SoundFonts" "${bundle_contents}/Resources/VST3-SDK"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${producer_soundfont}" "${producer_soundfont_license}"
        "${bundle_contents}/Resources/SoundFonts"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${producer_vst3_license}"
        "${bundle_contents}/Resources/VST3-SDK"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/Info.plist"
        "${bundle_contents}/Info.plist"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
        "${cargo_directory}/${cargo_profile}/producer-prototype" "$<TARGET_FILE:producer_prototype_bridge>"
        "${bundle_contents}/MacOS"
    DEPENDS producer_prototype_bridge
    USES_TERMINAL VERBATIM)

if(APPLE)
    target_sources(producer_prototype_bridge PRIVATE macos_audio.cpp macos_input.mm)
    set_source_files_properties(macos_input.mm PROPERTIES COMPILE_OPTIONS -fobjc-arc)
    target_link_libraries(producer_prototype_bridge PRIVATE
        "-framework AppKit" "-framework AVFoundation" "-framework CoreAudio" "-framework CoreAudioKit"
        "-framework CoreFoundation")
    find_program(producer_codesign codesign REQUIRED)
    add_custom_command(TARGET producer_rust_prototype POST_BUILD
        COMMAND "${producer_codesign}" --force --sign -
            "${bundle_contents}/MacOS/$<TARGET_FILE_NAME:producer_prototype_bridge>"
        COMMAND "${producer_codesign}" --force --sign -
            "${CMAKE_CURRENT_BINARY_DIR}/Producer Rust Prototype.app"
        VERBATIM)
endif()
