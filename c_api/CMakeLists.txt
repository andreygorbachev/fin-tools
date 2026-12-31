project("${PROJECT_NAME}_c-api" LANGUAGES CXX)

# the C API (a DLL), used by the Excel add-in in excel/, which refers to it by its name (fin-tools_c-api) in its Declare statements,
# and by the Python bindings in python/, which look for it by its file name

add_subdirectory(src)
add_subdirectory(test)
