juce_add_gui_app(producer_desktop
    PRODUCT_NAME "DirectMusic Producer"
    COMPANY_NAME "Producer Reconstruction"
    BUNDLE_ID "org.producer-reconstruction.desktop")
target_sources(producer_desktop PRIVATE src/Main.cpp src/appearance/ProducerLook.cpp src/editors/Timeline.cpp src/editors/ProducerProperties.cpp src/editors/BandEditor.cpp src/editors/StyleEditor.cpp src/editors/ChordMapEditor.cpp src/editors/DlsEditor.cpp src/editors/WaveEditor.cpp src/playback/DlsPlayback.cpp src/playback/WavePlayback.cpp src/playback/StylePlayback.cpp src/playback/StylePlayer.cpp src/playback/AudioExport.cpp)
target_sources(producer_desktop PRIVATE src/editors/PatternRoll.cpp src/editors/HarmonyKeyboard.cpp src/playback/SegmentPlayback.cpp)
target_sources(producer_desktop PRIVATE src/editors/AudioPathEditor.cpp src/editors/ObjectGraphEditor.cpp src/editors/ToolGraphEditor.cpp src/editors/ScriptEditor.cpp src/playback/ScriptTrackPlayback.cpp)
target_sources(producer_desktop PRIVATE src/editors/SegmentCreation.cpp src/editors/NewFileDialog.cpp src/editors/ScriptMessageWindow.cpp src/editors/StylePlayerDialog.cpp)
target_sources(producer_desktop PRIVATE src/editors/NoteColourDialog.cpp src/editors/NoteBatchDialog.cpp)
target_sources(producer_desktop PRIVATE src/editors/TimedEventDialogs.cpp)
target_sources(producer_desktop PRIVATE src/editors/BandInstruments.cpp)
target_sources(producer_desktop PRIVATE src/appearance/Workspace.cpp src/appearance/SecondaryToolbar.cpp src/appearance/OutputStatusToolbar.cpp src/appearance/HelpWindow.cpp)
juce_add_binary_data(producer_help_data NAMESPACE ProducerHelpData SOURCES
    assets/help/catalog.json assets/help/catalog_ja.json)
target_sources(producer_desktop PRIVATE src/appearance/HelpCatalog.cpp)
target_link_libraries(producer_desktop PRIVATE producer_help_data)
target_sources(producer_desktop PRIVATE src/appearance/TransportOptions.cpp src/appearance/DlsConditionsToolbar.cpp)
target_sources(producer_desktop PRIVATE src/appearance/FloatingStatusWindow.cpp)
target_sources(producer_desktop PRIVATE src/appearance/ApplicationSettings.cpp)
target_sources(producer_desktop PRIVATE src/appearance/IconAssets.cpp)
target_sources(producer_desktop PRIVATE src/playback/WaveCapture.cpp src/playback/MidiPerformanceCapture.cpp)
target_link_libraries(producer_desktop PRIVATE producer_project producer_engine
    juce::juce_gui_extra juce::juce_audio_processors producer_warnings juce::juce_recommended_config_flags)
target_compile_definitions(producer_desktop PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_PLUGINHOST_VST3=1 JUCE_PLUGINHOST_AU=1
    JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:producer_desktop,JUCE_PRODUCT_NAME>"
    JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:producer_desktop,JUCE_VERSION>")

target_sources(producer_desktop PRIVATE src/playback/SoundFontPlayback.cpp src/playback/PluginRack.cpp src/appearance/PluginInstruments.cpp)
include(${PROJECT_SOURCE_DIR}/cmake/GeneralUserGS.cmake)
producer_generaluser_gs_assets(producer_soundfont producer_soundfont_license)
set_source_files_properties("${producer_soundfont}" "${producer_soundfont_license}"
  PROPERTIES HEADER_FILE_ONLY TRUE MACOSX_PACKAGE_LOCATION "Resources/SoundFonts")
target_sources(producer_desktop PRIVATE "${producer_soundfont}" "${producer_soundfont_license}")

if(APPLE)
  target_sources(producer_desktop PRIVATE src/editors/ProjectFiles_mac.mm src/appearance/DragCursor_mac.mm src/appearance/HelpPrint_mac.mm)
  find_library(producer_core_audio_kit CoreAudioKit REQUIRED)
  target_link_libraries(producer_desktop PRIVATE "${producer_core_audio_kit}")
endif()

set(producer_vst3_license "${PROJECT_SOURCE_DIR}/third_party/JUCE/modules/juce_audio_processors_headless/format_types/VST3_SDK/LICENSE.txt")
set_source_files_properties("${producer_vst3_license}"
  PROPERTIES HEADER_FILE_ONLY TRUE MACOSX_PACKAGE_LOCATION "Resources/VST3-SDK")
target_sources(producer_desktop PRIVATE "${producer_vst3_license}")

foreach(icon_group IN ITEMS toolbar tree controls cursors)
  file(GLOB producer_icons CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/assets/icons/${icon_group}/*.svg")
  if(APPLE)
    set_source_files_properties(${producer_icons}
      PROPERTIES HEADER_FILE_ONLY TRUE MACOSX_PACKAGE_LOCATION "Resources/icons/${icon_group}")
    target_sources(producer_desktop PRIVATE ${producer_icons})
  else()
    foreach(icon IN LISTS producer_icons)
      get_filename_component(icon_filename "${icon}" NAME)
      configure_file("${icon}" "icons/${icon_group}/${icon_filename}" COPYONLY)
    endforeach()
  endif()
endforeach()
if(NOT APPLE)
  target_compile_definitions(producer_desktop PRIVATE PRODUCER_ICON_DIRECTORY="${CMAKE_CURRENT_BINARY_DIR}/icons")
endif()
