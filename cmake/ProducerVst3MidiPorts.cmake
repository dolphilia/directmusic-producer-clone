function(producer_vst3_midi_ports)
  set(juce_modules "${PROJECT_SOURCE_DIR}/third_party/JUCE/modules")
  set(module "${juce_modules}/juce_audio_processors_headless")
  set(code "${PROJECT_SOURCE_DIR}/apps/desktop/src/playback")
  set(patch_file "${PROJECT_SOURCE_DIR}/cmake/patches/juce-vst3-midi-ports.patch")
  set(output "${PROJECT_BINARY_DIR}/producer-vst3-midi-ports")
  set(staging "${output}/staging")
  set(headers juce_VST3Common.h juce_VST3PluginFormatImpl.h)
  file(MAKE_DIRECTORY "${staging}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${patch_file}")
  foreach(header IN LISTS headers)
    set(source "${module}/format_types/${header}")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${source}")
    file(READ "${source}" original)
    string(REPLACE "\r\n" "\n" original "${original}")
    file(WRITE "${staging}/${header}" "${original}")
  endforeach()
  execute_process(COMMAND /usr/bin/patch -s -F 0 -p1 -i "${patch_file}"
    WORKING_DIRECTORY "${staging}" COMMAND_ERROR_IS_FATAL ANY)
  foreach(header IN LISTS headers)
    file(COPY_FILE "${staging}/${header}" "${output}/${header}" ONLY_IF_DIFFERENT)
  endforeach()
  file(CONFIGURE OUTPUT "${output}/overlay.json" CONTENT [=[
{
  "version": 0,
  "use-external-names": false,
  "roots": [
    {"type":"file", "name":"@module@/format_types/juce_VST3Common.h",
     "external-contents":"@output@/juce_VST3Common.h"},
    {"type":"file", "name":"@module@/format_types/juce_VST3PluginFormatImpl.h",
     "external-contents":"@output@/juce_VST3PluginFormatImpl.h"}
  ]
}
]=] @ONLY)
  foreach(source "${module}/juce_audio_processors_headless.mm" "${code}/../appearance/Vst3Editor_mac.mm")
    set_property(SOURCE "${source}" APPEND PROPERTY
      COMPILE_OPTIONS "-ivfsoverlay;${output}/overlay.json;-include;${code}/Vst3MidiPorts.h")
    set_property(SOURCE "${source}" APPEND PROPERTY OBJECT_DEPENDS
      "${output}/juce_VST3Common.h;${output}/juce_VST3PluginFormatImpl.h;${output}/overlay.json")
  endforeach()
endfunction()
