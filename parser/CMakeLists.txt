project("${PROJECT_NAME}_parser" LANGUAGES CXX)

# reading dates from text, used by c_api (header-only)

add_library(${PROJECT_NAME} INTERFACE)

target_include_directories(${PROJECT_NAME} INTERFACE
  include
)

# to make IDE to show this file as part of the project
target_sources(${PROJECT_NAME} PRIVATE
  include/parse.h
)

add_subdirectory(test)
