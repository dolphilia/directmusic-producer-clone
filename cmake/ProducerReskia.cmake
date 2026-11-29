include_guard(GLOBAL)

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
