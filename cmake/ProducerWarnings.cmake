add_library(producer_warnings INTERFACE)
target_compile_options(producer_warnings INTERFACE
    $<$<CXX_COMPILER_ID:AppleClang,Clang,GNU>:-Wall;-Wextra;-Wpedantic>)
