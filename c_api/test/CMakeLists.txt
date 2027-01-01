project("${PROJECT_NAME}_test" LANGUAGES CXX)

add_executable(${PROJECT_NAME}
  as_of_date.cpp
  check.cpp
  return.cpp
  dll.cpp
)

target_link_libraries(${PROJECT_NAME} PRIVATE
  fin-tools_c-api
  GTest::gtest_main
)

# on Windows the test executable finds fin-tools_c-api.dll only next to itself or on the PATH, so copy it there
# (before gtest_discover_tests, which runs the executable after the build)
if(WIN32)
  add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_RUNTIME_DLLS:${PROJECT_NAME}> $<TARGET_FILE_DIR:${PROJECT_NAME}>
    COMMAND_EXPAND_LISTS
  )
endif()

include(GoogleTest)
gtest_discover_tests(${PROJECT_NAME})
