set(bridge_sources "${CMAKE_CURRENT_SOURCE_DIR}/../rust-prototype")
set(playback_sources "${CMAKE_CURRENT_SOURCE_DIR}/../desktop/src/playback")
set(editor_sources "${CMAKE_CURRENT_SOURCE_DIR}/../desktop/src/editors")

add_library(producer_prototype_bridge SHARED
    "${bridge_sources}/bridge.cpp"
    "${bridge_sources}/plugin_project.cpp"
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
target_include_directories(producer_prototype_bridge
    PUBLIC "${bridge_sources}"
    PRIVATE "${playback_sources}" "${editor_sources}")
target_link_libraries(producer_prototype_bridge PRIVATE
    producer_project producer_engine producer_warnings juce::juce_events juce::juce_audio_processors
    juce::juce_gui_basics)
target_compile_definitions(producer_prototype_bridge PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_PLUGINHOST_AU=1)

if(APPLE)
    target_sources(producer_prototype_bridge PRIVATE "${bridge_sources}/macos_audio.cpp" "${bridge_sources}/macos_input.mm")
    set_source_files_properties("${bridge_sources}/macos_input.mm" PROPERTIES COMPILE_OPTIONS -fobjc-arc)
    target_link_libraries(producer_prototype_bridge PRIVATE
        "-framework AppKit" "-framework AVFoundation" "-framework CoreAudio" "-framework CoreAudioKit"
        "-framework CoreFoundation")
endif()
