project("${PROJECT_NAME}_test" LANGUAGES CXX)

add_executable(${PROJECT_NAME}
  fin_calendar_server.cpp
)

target_link_libraries(${PROJECT_NAME} PRIVATE
  fin-tools_server
  GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(${PROJECT_NAME})
