cmake_minimum_required(VERSION 3.24)

set(producer_desktop_name "DirectMusic Producer")
set(producer_desktop_bundle_id "org.producer-reconstruction.desktop")

add_executable(producer_desktop MACOSX_BUNDLE)
set_target_properties(producer_desktop PROPERTIES
    OUTPUT_NAME "${producer_desktop_name}"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/producer_desktop_artefacts/$<CONFIG>"
    MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/Info.plist.in"
    MACOSX_BUNDLE_BUNDLE_NAME "${producer_desktop_name}"
    MACOSX_BUNDLE_GUI_IDENTIFIER "${producer_desktop_bundle_id}"
    MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}")
target_sources(producer_desktop PRIVATE src/Main.cpp src/editors/Timeline.cpp src/editors/ProducerProperties.cpp src/editors/BandEditor.cpp src/editors/StyleEditor.cpp src/editors/PatternEditor.cpp src/editors/ChordMapEditor.cpp src/editors/DlsEditor.cpp src/editors/WaveEditor.cpp src/editors/WaveTrackEditor.cpp src/playback/DlsPlayback.cpp src/playback/WavePlayback.cpp src/playback/StylePlayback.cpp src/playback/StylePlayer.cpp src/playback/AudioExport.cpp)
target_sources(producer_desktop PRIVATE src/editors/PatternRoll.cpp src/editors/HarmonyKeyboard.cpp src/playback/SegmentPlayback.cpp)
target_sources(producer_desktop PRIVATE src/editors/AudioPathEditor.cpp src/editors/ObjectGraphEditor.cpp src/editors/ToolGraphEditor.cpp src/editors/ScriptEditor.cpp src/playback/ScriptTrackPlayback.cpp)
target_sources(producer_desktop PRIVATE src/editors/SegmentCreation.cpp src/editors/NewFileDialog.cpp src/editors/ScriptMessageWindow.cpp)
target_sources(producer_desktop PRIVATE src/editors/NoteBatchDialog.cpp)
target_sources(producer_desktop PRIVATE src/editors/TimedEventDialogs.cpp)
target_sources(producer_desktop PRIVATE src/editors/BandInstruments.cpp)
target_sources(producer_desktop PRIVATE src/appearance/Workspace.cpp src/appearance/SecondaryToolbar.cpp src/appearance/OutputStatusToolbar.cpp src/appearance/HelpWindow.cpp)
juce_add_binary_data(producer_help_data NAMESPACE ProducerHelpData SOURCES
    assets/help/catalog.json assets/help/catalog_ja.json)
target_sources(producer_desktop PRIVATE src/appearance/HelpCatalog.cpp)
target_link_libraries(producer_desktop PRIVATE producer_help_data)
target_sources(producer_desktop PRIVATE src/appearance/TransportOptions.cpp src/appearance/DlsConditionsToolbar.cpp)
target_sources(producer_desktop PRIVATE src/appearance/FloatingStatusWindow.cpp)
target_sources(producer_desktop PRIVATE src/appearance/ReskiaDragImage.cpp)
target_sources(producer_desktop PRIVATE src/appearance/ApplicationSettings.cpp)
target_sources(producer_desktop PRIVATE src/playback/WaveCapture.cpp src/playback/MidiPerformanceCapture.cpp)
target_link_libraries(producer_desktop PRIVATE producer_project producer_engine
    producer_warnings juce::juce_recommended_config_flags)
target_compile_definitions(producer_desktop PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_PLUGINHOST_VST3=1 JUCE_PLUGINHOST_AU=1
    JUCE_APPLICATION_NAME_STRING="${producer_desktop_name}"
    JUCE_APPLICATION_VERSION_STRING="${PROJECT_VERSION}")

target_sources(producer_desktop PRIVATE src/appearance/MenuModel.cpp src/appearance/NativeApplicationCommands.cpp
    src/appearance/ClassicContextMenu.cpp src/editors/NativePcmButtons.cpp)
set(default_reskia_source "$ENV{PRODUCER_DESKTOP_RESKIA_ROOT}")
set(default_reskia_library "$ENV{PRODUCER_DESKTOP_RESKIA_LIBRARY}")
if(NOT default_reskia_source)
    set(default_reskia_source "${PRODUCER_C_PROTOTYPE_RESKIA_ROOT}")
endif()
if(NOT default_reskia_library)
    set(default_reskia_library "${PRODUCER_C_PROTOTYPE_RESKIA_LIBRARY}")
endif()
set(PRODUCER_DESKTOP_RESKIA_ROOT "${default_reskia_source}" CACHE PATH "Fixed Reskia checkout")
set(PRODUCER_DESKTOP_RESKIA_LIBRARY "${default_reskia_library}" CACHE FILEPATH "Built Reskia shared library")
include("${PROJECT_SOURCE_DIR}/cmake/ProducerReskia.cmake")
include("${PROJECT_SOURCE_DIR}/cmake/ProducerClay.cmake")
producer_require_clay(producer_desktop_clay)
set(producer_desktop_clay_license "${producer_desktop_clay}/LICENSE.md")
set_source_files_properties("${producer_desktop_clay_license}" PROPERTIES MACOSX_PACKAGE_LOCATION "Resources/Clay")
target_sources(producer_desktop PRIVATE "${producer_desktop_clay_license}")
producer_import_reskia(producer_desktop_reskia "${PRODUCER_DESKTOP_RESKIA_ROOT}" "${PRODUCER_DESKTOP_RESKIA_LIBRARY}")
producer_verify_reskia_checkout("${PRODUCER_DESKTOP_RESKIA_ROOT}")
find_library(producer_sequence_core_graphics CoreGraphics REQUIRED)
find_library(producer_sequence_core_text CoreText REQUIRED)
find_library(producer_sequence_core_foundation CoreFoundation REQUIRED)
find_library(producer_sequence_appkit AppKit REQUIRED)
find_library(producer_sequence_image_io ImageIO REQUIRED)
find_library(producer_sequence_quartz_core QuartzCore REQUIRED)
add_library(producer_sequence_raster STATIC
    src/sequence/SequenceRaster.cpp src/sequence/SequenceScene.cpp src/sequence/SequenceView_mac.mm
    src/sequence/WaveformPaint.cpp src/sequence/DlsInstrumentPaint.cpp
    src/appearance/ChoiceListPaint.cpp src/appearance/ClassicButtonPaint.cpp src/appearance/ClassicWarningPaint.cpp
    src/appearance/ContainerFilesPaint.cpp src/appearance/PChannelFormPaint.cpp
    src/appearance/ClassicComboPaint.cpp src/appearance/ClassicChoicePopup_mac.mm src/appearance/BeatDivisionPaint.cpp
    src/appearance/RetainedMenuLayout.c src/appearance/RetainedClassicCheckbox.cpp
    src/appearance/NativeSettingsWindow_mac.mm src/editors/ContainerFilesWindow_mac.mm
    src/appearance/NativePluginAssignmentsWindow_mac.mm src/appearance/NativePluginParameterWindow_mac.mm
    src/appearance/ClassicVerticalScrollArea_mac.mm src/appearance/NativeHelpArticle_mac.mm
    src/appearance/NativeHelpTopicList_mac.mm src/appearance/NativeHelpContents_mac.mm
    src/appearance/NativeHelpWindow_mac.mm
    src/appearance/NativeAppKitWindow_mac.mm src/appearance/NativeSynthStatus_mac.mm
    src/appearance/FloatingPalettePaint.cpp src/appearance/NativeFloatingPalette_mac.mm
    src/appearance/NativeIconAssets_mac.mm src/appearance/NativeDlsAuditionControls_mac.mm
    src/appearance/NativeOutputStatusControls_mac.mm
    src/appearance/NativeToolbarChoice_mac.mm src/appearance/NativeTransportOptionsControls_mac.mm
    src/appearance/NativeBookmarksToolbar_mac.mm src/appearance/NativeWorkspaceToolbar_mac.mm
    src/appearance/NativeStandardToolbar_mac.mm src/appearance/NativeExportToolbar_mac.mm
    src/appearance/NativeTransportToolbar_mac.mm src/appearance/NativeSequenceToolbar_mac.mm
    src/appearance/NativeSecondaryToolbar_mac.mm src/appearance/NativeMainStatus_mac.mm
    src/appearance/NativeToolbarDockFrame_mac.mm src/editors/NativeNoteColourWindow_mac.mm
    src/editors/NativeWaveTrackProperties_mac.mm src/appearance/PropertiesPlaceholder_mac.mm
    src/editors/NativeFileProperties_mac.mm src/editors/NativeProjectProperties_mac.mm
    src/editors/NativeScriptRoutineProperties_mac.mm src/editors/NativeSegmentTriggerProperties_mac.mm
    src/editors/NativeTimedPositionControls_mac.mm src/editors/NativeTimedTrackProperties_mac.mm
    src/editors/NativeLyricProperties_mac.mm src/editors/NativeMarkerProperties_mac.mm
    src/editors/NativeSignpostProperties_mac.mm src/editors/NativeGrooveProperties_mac.mm
    src/editors/NativeChordConnectionProperties_mac.mm src/editors/NativeChordMapProperties_mac.mm
    src/editors/NativeEmbeddedAudioPathProperties_mac.mm
    src/editors/NativeScriptProperties_mac.mm
    src/editors/NativeStyleReferenceProperties_mac.mm
    src/editors/NativeParameterCurveProperties_mac.mm
    src/editors/NativeEchoCurveProperties_mac.mm
    src/editors/NativeSegmentLoopProperties_mac.mm
    src/editors/NativeDocumentInfoProperties_mac.mm src/editors/NativeWaveInfoProperties_mac.mm
    src/editors/NativeWaveCompressionProperties_mac.mm src/editors/NativeWaveSampleProperties_mac.mm
    src/editors/NativeDlsPlaybackProperties_mac.mm src/editors/NativeDlsRegionProperties_mac.mm
    src/editors/NativeMotifProperties_mac.mm
    src/editors/NativePatternTrackPatternProperties_mac.mm src/editors/NativePatternTrackPartProperties_mac.mm
    src/editors/NativeSegmentBoundaryProperties_mac.mm
    src/editors/NativeSegmentOverviewProperties_mac.mm
    src/editors/NativePropertyRows_mac.mm src/editors/NativeStyleSeedProperties_mac.mm src/editors/HarmonyKeyboardPaint.cpp
    src/editors/NativeChordTrackKeyProperties_mac.mm src/editors/NativeChordInversionProperties_mac.mm
    src/editors/NativeChordScaleProperties_mac.mm src/editors/NativeHarmonyKeyboard_mac.mm
    src/editors/NativeBandEventProperties_mac.mm src/editors/NativeBandInstrumentProperties_mac.mm
    src/editors/NativeTimingProperties_mac.mm
    src/editors/NativeSwitchPointProperties_mac.mm src/editors/NativePatternVariationProperties_mac.mm
    src/editors/NativeNoteProperties_mac.mm src/editors/NativeCurveResetProperties_mac.mm
    src/editors/NativeCurveProperties_mac.mm
    src/editors/NativeWaveItemProperties_mac.mm
    src/appearance/NativeMinimisedStrip.cpp
    src/appearance/AppKitProjectTreeRows_mac.mm src/appearance/AppKitProjectTreeDockControl_mac.mm
    src/appearance/NativeDragPreview_mac.mm src/appearance/AppKitControlButtons_mac.mm
    src/appearance/AppKitAssignmentCells_mac.mm src/appearance/AppKitTableHeaderInput_mac.mm
    src/appearance/AppKitEditorPointer_mac.mm
    src/appearance/AppKitZoomButtons_mac.mm
    src/appearance/AppKitWorkspaceView_mac.mm src/appearance/AppKitDocumentHost_mac.mm
    src/appearance/AppKitMenuHeadings_mac.mm
    src/appearance/EchoRoutesWindow_mac.mm
    src/appearance/ScrollbarPaint.cpp src/appearance/AppKitHorizontalScrollbar_mac.mm
    src/appearance/ClassicTextInput_mac.mm src/appearance/ClassicDialogControls_mac.mm src/appearance/AppKitContentSheet_mac.mm
    src/appearance/ClassicMessageWindow_mac.mm
    src/appearance/ApplicationWarningWindow_mac.mm src/appearance/AlternateTempoWindow_mac.mm
    src/appearance/AddWavePartWindow_mac.mm
    src/appearance/MidiExportStartWindow_mac.mm src/appearance/FileOutputWarningWindow_mac.mm
    src/appearance/AppKitModalWindow_mac.mm src/editors/MuteRemapWindow_mac.mm
    src/editors/PChannelListWindow_mac.mm src/editors/NewFileWindow_mac.mm src/editors/DlsInstrumentWindow_mac.mm
    src/editors/SequencePartWindow_mac.mm src/editors/PatternPartChoiceWindow_mac.mm src/editors/PatternPartDisplayWindow_mac.mm
    src/editors/SegmentTracksWindow_mac.mm src/editors/AddParameterWindow_mac.mm src/editors/PatternLengthDialog_mac.mm
    src/editors/TimeSignatureDialog_mac.mm
    src/editors/ScriptRoutineWindow_mac.mm
    src/editors/SegmentTriggerWindow_mac.mm
    src/editors/NoteBatchWindow_mac.mm
    src/appearance/OutputChannelNameWindow_mac.mm
    src/appearance/GuidDialogContent_mac.mm src/appearance/TextEntryContent_mac.mm src/appearance/ExportRangeContent_mac.mm
    src/appearance/StyleSeedContent_mac.mm src/appearance/TextChoiceContent_mac.mm
    src/appearance/StylePlayerContent_mac.mm src/appearance/InsertEffectContent_mac.mm
    src/appearance/AudioPathBusesContent_mac.mm src/appearance/ContainerReferenceContent_mac.mm
    src/appearance/ProgressPaint.cpp src/appearance/ScriptSourceInput_mac.mm
    src/appearance/PropertyFrame.cpp src/appearance/PropertyNumberInput_mac.mm
    src/appearance/SaveConfirmationPaint.cpp src/appearance/SaveConfirmationWindow_mac.mm)
target_include_directories(producer_sequence_raster PUBLIC src/sequence)
target_link_libraries(producer_sequence_raster PRIVATE
    producer_desktop_reskia "${producer_sequence_core_graphics}" "${producer_sequence_core_text}"
    "${producer_sequence_core_foundation}" "${producer_sequence_appkit}" "${producer_sequence_image_io}"
    "${producer_sequence_quartz_core}"
    producer_warnings)
target_link_libraries(producer_desktop PRIVATE producer_sequence_raster
    juce::juce_audio_processors_headless juce::juce_data_structures)
include("${PROJECT_SOURCE_DIR}/cmake/ProducerVst3MidiPorts.cmake")
producer_vst3_midi_ports()
find_library(producer_uniform_types UniformTypeIdentifiers REQUIRED)
target_link_libraries(producer_desktop PRIVATE "${producer_uniform_types}")
target_sources(producer_desktop PRIVATE src/appearance/AppKitApplication_mac.mm src/appearance/AppKitMainMenu_mac.mm
    src/appearance/AppKitFilePanel_mac.mm)
target_sources(producer_desktop PRIVATE src/appearance/PropertyTabs.cpp
    src/appearance/NativeFixedTable.cpp
    src/editors/NativeStyleForm.cpp
    src/appearance/PluginParameterEditor.cpp
    src/appearance/MetronomeOptionsWindow_mac.mm src/appearance/TransitionOptionsWindow_mac.mm
    src/appearance/PerformanceOptionsWindow_mac.mm src/appearance/SecondaryAuditionWindow_mac.mm
    src/appearance/AudioUnitEditor_mac.mm src/appearance/Vst3Editor_mac.mm src/editors/StylePlayerDialogNative.cpp
    src/editors/ScriptMessageWindow_mac.mm src/editors/SequenceControllerWindow_mac.mm
    src/editors/SequenceArticulationWindow_mac.mm src/editors/SequenceNoteExpressionWindow_mac.mm
    src/editors/SegmentLengthDialog_mac.mm)
if(BUILD_TESTING)
    add_executable(producer_sequence_raster_tests "${PROJECT_SOURCE_DIR}/tests/unit/sequence_raster_tests.cpp")
    target_include_directories(producer_sequence_raster_tests PRIVATE src/appearance)
    target_link_libraries(producer_sequence_raster_tests PRIVATE producer_sequence_raster producer_warnings)
    add_test(NAME producer_sequence_raster COMMAND producer_sequence_raster_tests)
endif()
set(reskia_license "${PRODUCER_DESKTOP_RESKIA_ROOT}/LICENSE")
set_source_files_properties("${reskia_license}" PROPERTIES
    HEADER_FILE_ONLY TRUE MACOSX_PACKAGE_LOCATION "Resources/Reskia")
target_sources(producer_desktop PRIVATE "${reskia_license}")
set_target_properties(producer_desktop PROPERTIES
    BUILD_WITH_INSTALL_RPATH ON
    INSTALL_RPATH "@executable_path/../Frameworks")
set(reskia_bundle_dir "$<TARGET_BUNDLE_CONTENT_DIR:producer_desktop>/Frameworks")
set_property(TARGET producer_desktop APPEND PROPERTY LINK_DEPENDS "${PRODUCER_DESKTOP_RESKIA_LIBRARY}")
add_custom_command(TARGET producer_desktop POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${reskia_bundle_dir}"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different "$<TARGET_FILE:producer_desktop_reskia>" "${reskia_bundle_dir}/libreskia.dylib"
    VERBATIM)

target_sources(producer_desktop PRIVATE src/playback/SoundFontPlayback.cpp src/playback/PluginRack.cpp
  src/playback/HalionPresetCatalog.cpp src/playback/HalionStartupCheck_mac.mm src/appearance/PluginInstruments.cpp
  src/appearance/HalionAutomationWindow_mac.mm src/appearance/HalionMixerWindow_mac.mm
  src/editors/HalionProgramBrowser_mac.mm src/editors/HalionReferenceAudit.cpp src/editors/HalionReferenceWindow_mac.mm)
find_package(SQLite3 REQUIRED)
if(TARGET SQLite3::SQLite3)
  target_link_libraries(producer_desktop PRIVATE SQLite3::SQLite3)
else()
  target_link_libraries(producer_desktop PRIVATE SQLite::SQLite3)
endif()
set(producer_halion_presets "${CMAKE_CURRENT_SOURCE_DIR}/assets/HalionLoader.vstpreset"
  "${CMAKE_CURRENT_SOURCE_DIR}/assets/HalionSonicExporter.vstpreset")
set_source_files_properties(${producer_halion_presets}
  PROPERTIES HEADER_FILE_ONLY TRUE MACOSX_PACKAGE_LOCATION "Resources/Instruments")
target_sources(producer_desktop PRIVATE ${producer_halion_presets})
include(${PROJECT_SOURCE_DIR}/cmake/GeneralUserGS.cmake)
producer_generaluser_gs_assets(producer_soundfont producer_soundfont_license)
set_source_files_properties("${producer_soundfont}" "${producer_soundfont_license}"
  PROPERTIES HEADER_FILE_ONLY TRUE MACOSX_PACKAGE_LOCATION "Resources/SoundFonts")
target_sources(producer_desktop PRIVATE "${producer_soundfont}" "${producer_soundfont_license}")

target_sources(producer_desktop PRIVATE src/editors/ProjectFiles_mac.mm src/appearance/HelpPrint_mac.mm)
include("${PROJECT_SOURCE_DIR}/cmake/ProducerLocalLibraries.cmake")
producer_add_local_library(libfileclipboard fileclipboard::fileclipboard)
producer_add_local_library(libfiledialogbridge filedialogbridge::filedialogbridge)
producer_add_local_library(libatomicwrite atomicwrite::atomicwrite)
producer_add_local_library(libwindowhost windowhost::windowhost)
producer_add_local_library(libuicomponents uicomponents::classic)
producer_add_local_library(libuisurface uisurface::uisurface)
producer_add_local_library(libaccessibilitybridge accessibilitybridge::accessibilitybridge)
if(TARGET libcocoa::libcocoa)
    get_target_property(libcocoa_source_dir libcocoa::libcocoa SOURCE_DIR)
    get_filename_component(libcocoa_license "${libcocoa_source_dir}/../LICENSE" ABSOLUTE)
    set_source_files_properties("${libcocoa_license}" PROPERTIES
        HEADER_FILE_ONLY TRUE MACOSX_PACKAGE_LOCATION "Resources/libcocoa")
    target_sources(producer_desktop PRIVATE "${libcocoa_license}")
endif()
target_link_libraries(producer_desktop PRIVATE
    fileclipboard::fileclipboard filedialogbridge::filedialogbridge atomicwrite::atomicwrite)
target_include_directories(producer_sequence_raster SYSTEM PRIVATE "${producer_desktop_clay}")
target_link_libraries(producer_sequence_raster PRIVATE windowhost::windowhost uicomponents::core uicomponents::classic)
target_link_libraries(producer_sequence_raster PRIVATE uisurface::uisurface libcocoa::libcocoa
    accessibilitybridge::accessibilitybridge)
find_library(producer_core_audio_kit CoreAudioKit REQUIRED)
target_link_libraries(producer_desktop PRIVATE "${producer_core_audio_kit}")

set(producer_vst3_license "${PROJECT_SOURCE_DIR}/third_party/JUCE/modules/juce_audio_processors_headless/format_types/VST3_SDK/LICENSE.txt")
set_source_files_properties("${producer_vst3_license}"
  PROPERTIES HEADER_FILE_ONLY TRUE MACOSX_PACKAGE_LOCATION "Resources/VST3-SDK")
target_sources(producer_desktop PRIVATE "${producer_vst3_license}")

foreach(icon_group IN ITEMS toolbar tree controls cursors)
  file(GLOB producer_icons CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/assets/icons/${icon_group}/*.svg")
  set_source_files_properties(${producer_icons}
    PROPERTIES HEADER_FILE_ONLY TRUE MACOSX_PACKAGE_LOCATION "Resources/icons/${icon_group}")
  target_sources(producer_desktop PRIVATE ${producer_icons})
endforeach()
