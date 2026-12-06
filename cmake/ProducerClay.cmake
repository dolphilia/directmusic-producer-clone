include_guard(GLOBAL)
include(FetchContent)

function(producer_require_clay output)
    if(POLICY CMP0135)
        cmake_policy(SET CMP0135 NEW)
    endif()
    FetchContent_Declare(producer_clay
        URL https://codeload.github.com/nicbarker/clay/tar.gz/b25a31c1a152915cd7dd6796e6592273e5a10aac
        URL_HASH SHA256=1cba69296adf4efb57dbabc46076f0d50912319ed703d372c655e6a45c47129d
        TLS_VERIFY TRUE
        SOURCE_SUBDIR header-only)
    FetchContent_MakeAvailable(producer_clay)
    file(SHA256 "${producer_clay_SOURCE_DIR}/clay.h" clay_header)
    if(NOT clay_header STREQUAL "c97241cc423af3fa11267978adce9cbb46274a2ad0709a5d4b2b1092dc27599d")
        message(FATAL_ERROR "Clay must match the Producer pin b25a31c1a152915cd7dd6796e6592273e5a10aac.")
    endif()
    set(${output} "${producer_clay_SOURCE_DIR}" PARENT_SCOPE)
endfunction()
