add_library(producer_formats STATIC src/riff.cpp src/atomic_output.cpp src/directmusic.cpp src/project.cpp src/segment_edit.cpp src/smf.cpp src/midi_segment.cpp src/band.cpp src/style.cpp src/style_player.cpp src/chord.cpp src/chord_map.cpp src/signpost.cpp src/compose_chords.cpp src/dls_edit.cpp src/wave_edit.cpp src/wave_track.cpp)
target_sources(producer_formats PRIVATE src/command.cpp src/cues.cpp src/mute.cpp src/param_control.cpp src/tool_graph.cpp src/segment_trigger.cpp)
target_sources(producer_formats PRIVATE src/audio_path.cpp src/container.cpp src/script.cpp src/script_track.cpp)
target_sources(producer_formats PRIVATE src/sequence_articulation.cpp src/sequence_note_expression.cpp)
target_sources(producer_formats PRIVATE
  src/riff_chunk.c src/sequence_records.c src/smf_vlq.c src/smf_track.c src/smf_container.c
  src/pcm_wave_encoding.c src/atomic_file.c src/pcm_wave_output.cpp
  src/dls_conditions.cpp src/sound_font.cpp)
target_include_directories(producer_formats PUBLIC include)
target_link_libraries(producer_formats PUBLIC producer_music PRIVATE producer_warnings)
target_compile_features(producer_formats PUBLIC cxx_std_20)
set_target_properties(producer_formats PROPERTIES C_STANDARD 17 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
