project("${PROJECT_NAME}_test" LANGUAGES NONE)

# the tests (with unittest, from Python's standard library), if there is a Python: the build copies them to this folder of the build,
# and they find the module (with the library next to it) in python/ of the build through PYTHONPATH;
# not with the sanitizers (as in CI), as their runtime would have to be loaded into Python before anything else
# (the C API itself is tested with them in c_api/test)

add_custom_target(${PROJECT_NAME} ALL
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
    ${CMAKE_CURRENT_SOURCE_DIR}/test_fin_tools.py
    ${CMAKE_CURRENT_BINARY_DIR}
  # to make IDE to show this file as part of the project
  SOURCES
    test_fin_tools.py
)
add_dependencies(${PROJECT_NAME} fin-tools_python)

find_package(Python3 COMPONENTS Interpreter)
if(NOT Python3_Interpreter_FOUND)
  message(STATUS "No Python found, so the Python tests are not run")
elseif(CMAKE_CXX_FLAGS MATCHES "-fsanitize=")
  message(STATUS "Built with sanitizers, so the Python tests are not run")
else()
  add_test(
    NAME ${PROJECT_NAME}
    COMMAND Python3::Interpreter -m unittest -v test_fin_tools
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
  )
  cmake_path(GET CMAKE_CURRENT_BINARY_DIR PARENT_PATH module_folder) # python/ of the build
  set_tests_properties(${PROJECT_NAME} PROPERTIES ENVIRONMENT "PYTHONPATH=${module_folder}")
endif()
