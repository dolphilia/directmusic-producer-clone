include(FetchContent)

if(POLICY CMP0135)
  cmake_policy(SET CMP0135 NEW)
endif()
FetchContent_Declare(producer_generaluser_gs
  URL https://codeload.github.com/mrbumpy409/GeneralUser-GS/zip/684543d5e5efaef08d02be50dcda8d552478fa60
  URL_HASH SHA256=197207fffaf7bad496a1d5d9a44b0edd16efe97d53db42afb6c73cdbdefb4484
  TLS_VERIFY TRUE
)
FetchContent_MakeAvailable(producer_generaluser_gs)

set(producer_soundfont "${producer_generaluser_gs_SOURCE_DIR}/GeneralUser-GS.sf2")
set(producer_soundfont_license "${producer_generaluser_gs_SOURCE_DIR}/documentation/LICENSE.txt")
set_source_files_properties("${producer_soundfont}" "${producer_soundfont_license}"
  PROPERTIES HEADER_FILE_ONLY TRUE MACOSX_PACKAGE_LOCATION "Resources/SoundFonts")
target_sources(producer_desktop PRIVATE "${producer_soundfont}" "${producer_soundfont_license}")
