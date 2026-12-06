include_guard(GLOBAL)

function(producer_verify_reskia_checkout source_root)
    set(required_revision "b7e15639ead362c657bc63224b20539c536ae0b5")
    find_package(Git REQUIRED)
    execute_process(COMMAND "${GIT_EXECUTABLE}" -C "${source_root}" rev-parse HEAD
        RESULT_VARIABLE status OUTPUT_VARIABLE revision OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
    if(NOT status EQUAL 0 OR NOT revision STREQUAL required_revision)
        message(FATAL_ERROR "The desktop Reskia checkout must be at ${required_revision}. Set PRODUCER_DESKTOP_RESKIA_ROOT to that checkout.")
    endif()
    execute_process(COMMAND "${GIT_EXECUTABLE}" -C "${source_root}" diff --quiet HEAD -- skia cmake LICENSE
        RESULT_VARIABLE changed)
    if(NOT changed EQUAL 0)
        message(FATAL_ERROR "The Reskia checkout has changes to its build inputs. Set PRODUCER_DESKTOP_RESKIA_ROOT to a checkout of ${required_revision}.")
    endif()
endfunction()

function(producer_import_reskia target source_root library)
    if(NOT EXISTS "${source_root}/skia/capi/sk_surfaces.h" OR NOT EXISTS "${library}")
        message(FATAL_ERROR "Provide the fixed Reskia source tree and its built shared library.")
    endif()
    file(REAL_PATH "${source_root}/skia" include_dir)
    file(REAL_PATH "${library}" library_file)
    add_library(${target} SHARED IMPORTED)
    set_target_properties(${target} PROPERTIES
        IMPORTED_LOCATION "${library_file}"
        INTERFACE_INCLUDE_DIRECTORIES "${include_dir}")
endfunction()
