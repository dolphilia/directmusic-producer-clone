add_library(producer_project STATIC src/document.cpp src/document_history.c src/reference_path.c
  src/references.cpp src/session.cpp src/container_resolver.cpp src/script_session.cpp)
set_target_properties(producer_project PROPERTIES C_STANDARD 17 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
target_include_directories(producer_project PUBLIC include)
target_link_libraries(producer_project PUBLIC producer_music producer_formats PRIVATE producer_warnings)
