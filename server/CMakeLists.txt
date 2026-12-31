project("${PROJECT_NAME}_server" LANGUAGES CXX)

# an HTTP server (fin-calendar-server), linked statically to calendar (it does not use the C API in c_api), on cpp-httplib

add_subdirectory(src)
add_subdirectory(test)
