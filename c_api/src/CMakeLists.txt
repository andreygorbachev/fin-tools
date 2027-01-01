# project "fin-tools_c-api"

add_library(${PROJECT_NAME} SHARED
  dll.cpp
)

target_include_directories(${PROJECT_NAME} PUBLIC
  ../include
)

# to make IDE to show this file as part of the project
target_sources(${PROJECT_NAME} PRIVATE
  ../include/dll.h
  ../include/error_codes.h # should target_include_directories take care of a path here?
  ../include/return.h
  ../include/as_of_date.h
  ../include/check.h
)

target_link_libraries(${PROJECT_NAME} PUBLIC
  calendar
  fin-calendar_static-data
)

target_link_libraries(${PROJECT_NAME} PRIVATE
  fin-tools_parser
)
