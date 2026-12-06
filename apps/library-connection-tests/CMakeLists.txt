cmake_minimum_required(VERSION 3.24)
project(producer_library_connection_tests LANGUAGES C)

if(NOT CMAKE_SYSTEM_NAME STREQUAL "Darwin")
    message(FATAL_ERROR "The current connection tests target the macOS host.")
endif()
enable_language(OBJC)
enable_testing()
find_package(Git REQUIRED)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_OBJC_STANDARD 17)
set(CMAKE_OBJC_STANDARD_REQUIRED ON)
set(CMAKE_OBJC_EXTENSIONS OFF)
set(CONNECTION_TEST_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/../../.." CACHE PATH "Directory containing the four library Git checkouts")
set(CONNECTION_TEST_SCRATCH "" CACHE PATH "Existing scratch directory for generated save files")
if(NOT IS_ABSOLUTE "${CONNECTION_TEST_SCRATCH}" OR NOT IS_DIRECTORY "${CONNECTION_TEST_SCRATCH}")
    message(FATAL_ERROR "Set CONNECTION_TEST_SCRATCH to the absolute path of an existing scratch directory.")
endif()

function(add_pinned_library name revision)
    set(source "${CONNECTION_TEST_SOURCES}/${name}")
    if(NOT EXISTS "${source}/.git")
        message(FATAL_ERROR "Provide the ${name} Git checkout at ${source} (expected ${revision}).")
    endif()
    execute_process(COMMAND "${GIT_EXECUTABLE}" -C "${source}" rev-parse HEAD
        OUTPUT_VARIABLE actual OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
    execute_process(COMMAND "${GIT_EXECUTABLE}" -C "${source}" status --porcelain
        OUTPUT_VARIABLE changes OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
    if(NOT actual STREQUAL revision OR NOT changes STREQUAL "")
        message(FATAL_ERROR "${source} must be a clean checkout at ${revision}; found ${actual}.")
    endif()
    add_subdirectory("${source}" "deps/${name}" EXCLUDE_FROM_ALL)
endfunction()

set(BUILD_TESTING OFF)
set(BUILD_SHARED_LIBS OFF)
set(ATOMICWRITE_BUILD_EXAMPLES OFF)
set(FILECLIPBOARD_BUILD_EXAMPLE OFF)
set(FILEDIALOGBRIDGE_BUILD_EXAMPLE OFF)
set(IME_BUILD_TESTS OFF)
set(IME_BUILD_EXAMPLES OFF)
set(IME_ENABLE_MACOS ON)
add_pinned_library(libatomicwrite 4734689a52a70d4824df1109a0f5e381080f875f)
add_pinned_library(libfileclipboard cbb2fa12be78a90756aecb93ad93a07c3f07675c)
add_pinned_library(libfiledialogbridge ca2bfdd4f68456f46bd47460666d4f96877b86b6)
add_pinned_library(libimebridge eed49fa980e21a4604a76cb749114c06b9e24744)
add_subdirectory(../window-host-prototype deps/windowhost EXCLUDE_FROM_ALL)

add_executable(atomic_save_connection atomic_save.c)
target_link_libraries(atomic_save_connection PRIVATE atomicwrite::atomicwrite)

add_executable(clipboard_policy_tests paste_policy_tests.c paste_policy.c)

add_executable(macos_connections macos_connections.m clipboard_connections.m dialog_transfer.m dialog_selection_fixture.m paste_policy.c)
set_source_files_properties(clipboard_connections.m PROPERTIES
    INCLUDE_DIRECTORIES "${CONNECTION_TEST_SOURCES}/libfileclipboard/src")
target_compile_options(macos_connections PRIVATE "$<$<COMPILE_LANGUAGE:OBJC>:-fobjc-arc>")
target_link_libraries(macos_connections PRIVATE windowhost atomicwrite::atomicwrite
    fileclipboard::fileclipboard filedialogbridge::filedialogbridge imebridge::imebridge
    "$<LINK_LIBRARY:FRAMEWORK,AppKit>")

add_executable(connection_dialog_demo MACOSX_BUNDLE dialog_app.m dialog_transfer.m)
target_compile_options(connection_dialog_demo PRIVATE -fobjc-arc)
target_compile_definitions(connection_dialog_demo PRIVATE CONNECTION_TEST_SCRATCH="${CONNECTION_TEST_SCRATCH}")
target_link_libraries(connection_dialog_demo PRIVATE windowhost atomicwrite::atomicwrite
    filedialogbridge::filedialogbridge "$<LINK_LIBRARY:FRAMEWORK,AppKit>")
set_target_properties(connection_dialog_demo PROPERTIES OUTPUT_NAME "Producer File Dialog Test"
    MACOSX_BUNDLE_GUI_IDENTIFIER "org.producer-reconstruction.file-dialog-test")

add_test(NAME connection_atomic_save COMMAND atomic_save_connection "${CONNECTION_TEST_SCRATCH}")
add_test(NAME connection_clipboard COMMAND macos_connections --clipboard-probe)
add_test(NAME connection_clipboard_transfer COMMAND macos_connections --clipboard-transfer "${CONNECTION_TEST_SCRATCH}")
add_test(NAME connection_clipboard_policy COMMAND clipboard_policy_tests)
add_test(NAME connection_dialog_parent COMMAND macos_connections --dialog-parent)
add_test(NAME connection_dialog_transfer_cancel COMMAND macos_connections --dialog-transfer-cancel "${CONNECTION_TEST_SCRATCH}")
add_test(NAME connection_dialog_transfer_selected COMMAND macos_connections --dialog-transfer-selected "${CONNECTION_TEST_SCRATCH}")
add_test(NAME connection_ime_host COMMAND macos_connections --ime-host)
set_tests_properties(connection_atomic_save connection_clipboard connection_clipboard_transfer connection_clipboard_policy connection_dialog_parent
    connection_dialog_transfer_cancel connection_dialog_transfer_selected connection_ime_host
    PROPERTIES TIMEOUT 15)
