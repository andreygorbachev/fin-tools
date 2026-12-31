# project "fin-tools_server"

# the logic of the server (header-only), so that the tests can use it too
add_library(${PROJECT_NAME} INTERFACE)

target_include_directories(${PROJECT_NAME} INTERFACE
  ../include
)

# to make IDE to show this file as part of the project
target_sources(${PROJECT_NAME} PRIVATE
  ../include/fin_calendar_server.h
)

target_link_libraries(${PROJECT_NAME} INTERFACE
  fin-tools_parser
  calendar
  fin-calendar_static-data
  httplib::httplib
)


add_executable(${PROJECT_NAME}_fin-calendar-server
  main.cpp
)

# the name of the command (rather than fin-tools_server_fin-calendar-server)
set_target_properties(${PROJECT_NAME}_fin-calendar-server PROPERTIES
  OUTPUT_NAME fin-calendar-server
)

target_link_libraries(${PROJECT_NAME}_fin-calendar-server PRIVATE
  ${PROJECT_NAME}
)
