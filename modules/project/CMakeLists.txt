add_library(producer_project STATIC src/document.cpp src/references.cpp src/session.cpp src/container_resolver.cpp src/script_session.cpp)
target_include_directories(producer_project PUBLIC include)
target_link_libraries(producer_project PUBLIC producer_music producer_formats PRIVATE producer_warnings)
