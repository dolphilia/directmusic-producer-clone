cmake_minimum_required(VERSION 3.24)
project(producer_library_connection_tests LANGUAGES C)

enable_testing()
include("${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/ProducerLocalLibraries.cmake")
option(PRODUCER_BUILD_DESKTOP_PANEL_DEMO "Build the floating Project Tree connection demo" OFF)
if(WIN32 AND PRODUCER_BUILD_DESKTOP_PANEL_DEMO)
    set(UISURFACE_WIN32 ON)
    set(ACCESSIBILITYBRIDGE_WIN32 ON)
    producer_add_local_library(libwindowhost windowhost::windowhost)
    producer_add_local_library(libuisurface uisurface::uisurface)
    producer_add_local_library(libaccessibilitybridge accessibilitybridge::win32)
    add_executable(desktop_panel_connection desktop_panel_win32.c desktop_panel_model.c)
    target_compile_features(desktop_panel_connection PRIVATE c_std_17)
    target_compile_definitions(desktop_panel_connection PRIVATE _WIN32_WINNT=0x0A00)
    target_link_libraries(desktop_panel_connection PRIVATE windowhost::windowhost uisurface::uisurface
        accessibilitybridge::win32 comctl32 gdi32 ole32 user32)
    add_executable(desktop_panel_uia_reference desktop_panel_uia_reference.c)
    target_compile_features(desktop_panel_uia_reference PRIVATE c_std_17)
    target_link_libraries(desktop_panel_uia_reference PRIVATE ole32 oleaut32 user32)
    add_test(NAME connection_desktop_panel COMMAND desktop_panel_connection --self-test)
    add_test(NAME connection_desktop_panel_uia
        COMMAND desktop_panel_uia_reference "$<TARGET_FILE:desktop_panel_connection>")
    set_tests_properties(connection_desktop_panel connection_desktop_panel_uia
        PROPERTIES RESOURCE_LOCK windowserver TIMEOUT 30)
    return()
endif()
if(NOT CMAKE_SYSTEM_NAME STREQUAL "Darwin")
    message(FATAL_ERROR "Enable PRODUCER_BUILD_DESKTOP_PANEL_DEMO on Windows. Other connection tests require macOS.")
endif()
enable_language(OBJC)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_OBJC_STANDARD 17)
set(CMAKE_OBJC_STANDARD_REQUIRED ON)
set(CMAKE_OBJC_EXTENSIONS OFF)
set(CONNECTION_TEST_SCRATCH "" CACHE PATH "Existing scratch directory for generated save files")
if(NOT IS_ABSOLUTE "${CONNECTION_TEST_SCRATCH}" OR NOT IS_DIRECTORY "${CONNECTION_TEST_SCRATCH}")
    message(FATAL_ERROR "Set CONNECTION_TEST_SCRATCH to the absolute path of an existing scratch directory.")
endif()

set(IME_ENABLE_MACOS ON)
producer_add_local_library(libatomicwrite atomicwrite::atomicwrite)
producer_add_local_library(libfileclipboard fileclipboard::fileclipboard)
producer_add_local_library(libfiledialogbridge filedialogbridge::filedialogbridge)
producer_add_local_library(libimebridge imebridge::imebridge)
producer_add_local_library(libwindowhost windowhost::windowhost)

add_executable(atomic_save_connection atomic_save.c)
target_link_libraries(atomic_save_connection PRIVATE atomicwrite::atomicwrite)

add_executable(clipboard_policy_tests paste_policy_tests.c paste_policy.c)

add_executable(macos_connections macos_connections.m clipboard_connections.m dialog_transfer.m dialog_selection_fixture.m paste_policy.c)
get_target_property(fileclipboard_source fileclipboard::fileclipboard SOURCE_DIR)
set_source_files_properties(clipboard_connections.m PROPERTIES
    INCLUDE_DIRECTORIES "${fileclipboard_source}/src")
target_compile_options(macos_connections PRIVATE "$<$<COMPILE_LANGUAGE:OBJC>:-fobjc-arc>")
target_link_libraries(macos_connections PRIVATE windowhost::windowhost atomicwrite::atomicwrite
    fileclipboard::fileclipboard filedialogbridge::filedialogbridge imebridge::imebridge
    "$<LINK_LIBRARY:FRAMEWORK,AppKit>")

add_executable(connection_dialog_demo MACOSX_BUNDLE dialog_app.m dialog_transfer.m)
target_compile_options(connection_dialog_demo PRIVATE -fobjc-arc)
target_compile_definitions(connection_dialog_demo PRIVATE CONNECTION_TEST_SCRATCH="${CONNECTION_TEST_SCRATCH}")
target_link_libraries(connection_dialog_demo PRIVATE windowhost::windowhost atomicwrite::atomicwrite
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
if(TARGET libcocoa::libcocoa)
    add_executable(windowhost_native_reference windowhost_native_reference.m)
    target_compile_options(windowhost_native_reference PRIVATE -fobjc-arc)
    target_link_libraries(windowhost_native_reference PRIVATE windowhost::windowhost "$<LINK_LIBRARY:FRAMEWORK,AppKit>")
    add_test(NAME connection_windowhost_native_reference COMMAND windowhost_native_reference)
    set_tests_properties(connection_windowhost_native_reference PROPERTIES TIMEOUT 15)

    add_executable(filedialogbridge_native_reference filedialogbridge_native_reference.m)
    target_compile_options(filedialogbridge_native_reference PRIVATE -fobjc-arc)
    target_link_libraries(filedialogbridge_native_reference PRIVATE filedialogbridge::filedialogbridge
        "$<LINK_LIBRARY:FRAMEWORK,AppKit>" "$<LINK_LIBRARY:FRAMEWORK,UniformTypeIdentifiers>")
    foreach(case IN ITEMS rejection results cancel-race late-response restart parent-close)
        add_test(NAME "connection_filedialogbridge_native_${case}" COMMAND filedialogbridge_native_reference "${case}")
        set_tests_properties("connection_filedialogbridge_native_${case}" PROPERTIES RESOURCE_LOCK windowserver TIMEOUT 20)
    endforeach()
endif()
set_tests_properties(connection_atomic_save connection_clipboard connection_clipboard_transfer connection_clipboard_policy connection_dialog_parent
    connection_dialog_transfer_cancel connection_dialog_transfer_selected connection_ime_host
    PROPERTIES TIMEOUT 15)

if(PRODUCER_BUILD_DESKTOP_PANEL_DEMO)
    set(UISURFACE_MACOS ON)
    set(ACCESSIBILITYBRIDGE_MACOS ON)
    producer_add_local_library(libuisurface uisurface::uisurface)
    producer_add_local_library(libaccessibilitybridge accessibilitybridge::macos)

    add_executable(desktop_panel_connection MACOSX_BUNDLE desktop_panel_connection.c desktop_panel_model.c)
    target_link_libraries(desktop_panel_connection PRIVATE windowhost::windowhost libcocoa::libcocoa
        uisurface::uisurface accessibilitybridge::macos)
    set_target_properties(desktop_panel_connection PROPERTIES
        MACOSX_BUNDLE_GUI_IDENTIFIER org.producer-reconstruction.desktop-panel-connection)
    add_executable(desktop_panel_ax_reference desktop_panel_ax_reference.c)
    target_link_libraries(desktop_panel_ax_reference PRIVATE "$<LINK_LIBRARY:FRAMEWORK,ApplicationServices>")
    set(panel_test_launcher "${CMAKE_CURRENT_SOURCE_DIR}/run_macos_panel_test.sh")
    add_test(NAME connection_desktop_panel
        COMMAND /bin/sh "${panel_test_launcher}" "$<TARGET_BUNDLE_DIR:desktop_panel_connection>")
    add_test(NAME connection_desktop_panel_accesskit
        COMMAND /bin/sh "${panel_test_launcher}" "$<TARGET_BUNDLE_DIR:desktop_panel_connection>" --accesskit)
    set_tests_properties(connection_desktop_panel connection_desktop_panel_accesskit
        PROPERTIES RESOURCE_LOCK windowserver TIMEOUT 30)
endif()
