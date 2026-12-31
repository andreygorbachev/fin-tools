project("${PROJECT_NAME}_python" LANGUAGES NONE)

# Python bindings: fin_tools.py calls the C API (fin-tools_c-api) through ctypes, so they need nothing but Python itself;
# the module looks for the library in its own folder, so the build copies both there (to python/ in the build;
# the tests are in test, the example is in example/python)

add_custom_target(${PROJECT_NAME} ALL
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
    $<TARGET_FILE:fin-tools_c-api>
    ${CMAKE_CURRENT_SOURCE_DIR}/fin_tools.py
    ${CMAKE_CURRENT_BINARY_DIR}
  # to make IDE to show this file as part of the project
  SOURCES
    fin_tools.py
)
add_dependencies(${PROJECT_NAME} fin-tools_c-api)

add_subdirectory(test)
