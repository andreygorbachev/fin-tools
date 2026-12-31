project("${PROJECT_NAME}_python" LANGUAGES NONE)

# the example needs the module (python/fin_tools.py) and the C API (fin-tools_c-api) next to it,
# so the build copies all three to this folder of the build, where it is run with: python example.py

add_custom_target(${PROJECT_NAME} ALL
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
    $<TARGET_FILE:fin-tools_c-api>
    ${CMAKE_CURRENT_SOURCE_DIR}/../../python/fin_tools.py
    ${CMAKE_CURRENT_SOURCE_DIR}/example.py
    ${CMAKE_CURRENT_BINARY_DIR}
  # to make IDE to show this file as part of the project
  SOURCES
    example.py
)
add_dependencies(${PROJECT_NAME} fin-tools_c-api)
