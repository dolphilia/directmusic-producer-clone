add_library(producer_music STATIC src/time.cpp src/curve.cpp src/channel.cpp src/variation.cpp src/harmony.cpp src/parameter.cpp)
target_include_directories(producer_music PUBLIC include)
target_compile_features(producer_music PUBLIC cxx_std_20)
target_link_libraries(producer_music PRIVATE producer_warnings)
