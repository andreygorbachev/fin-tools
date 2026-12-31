project("${PROJECT_NAME}_excel" LANGUAGES NONE)

# a script to try the Excel add-in (excel/fin-calendar.xlam) with this example (Windows only): run-example-<configuration>.cmd in this folder of the build
# puts the C API (fin-tools_c-api.dll) on the PATH of a new Excel only, and opens fin-calendar.xlam and example.xlsx in it,
# so the add-in does not need to be installed in Excel's Add-ins (where it would fail without the DLL on the PATH)

if(WIN32)
  cmake_path(SET add_in NORMALIZE "${CMAKE_CURRENT_SOURCE_DIR}/../../excel/fin-calendar.xlam")

  file(GENERATE
    OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/run-example-$<CONFIG>.cmd"
    CONTENT "@echo off\nrem made by CMake from example/excel/CMakeLists.txt in fin-tools\nset \"PATH=$<SHELL_PATH:$<TARGET_FILE_DIR:fin-tools_c-api>>;%PATH%\"\nrem /x: a new Excel, which gets this PATH (an Excel already running would not)\nstart \"\" excel.exe /x \"$<SHELL_PATH:${add_in}>\" \"$<SHELL_PATH:${CMAKE_CURRENT_SOURCE_DIR}/example.xlsx>\"\n"
  )
endif()
