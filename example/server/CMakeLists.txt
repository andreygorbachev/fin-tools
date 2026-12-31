project("${PROJECT_NAME}_server" LANGUAGES CXX)

# a client of fin-calendar-server (server/), which has to be running when the example is run (CI starts one for it)

add_executable(${PROJECT_NAME}
  example.cpp
)

target_link_libraries(${PROJECT_NAME} PRIVATE
  httplib::httplib
)
