add_library(producer_music STATIC src/time.cpp src/tempo_clock.c src/timeline_meter.c src/curve.cpp src/automation_curve.c src/channel.cpp src/channel_routing.c
  src/variation.cpp src/harmony.cpp src/harmony_variation.c src/music_value.c src/parameter.cpp)
target_include_directories(producer_music PUBLIC include)
target_compile_features(producer_music PUBLIC cxx_std_20)
set_target_properties(producer_music PROPERTIES C_STANDARD 17 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
target_link_libraries(producer_music PRIVATE producer_warnings)
