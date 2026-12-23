cmake_minimum_required(VERSION 3.25)
project(GtkTutorialCpp LANGUAGES CXX)

enable_testing()

# Every folder that starts with two digits is one example.
file(GLOB example_dirs RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}"
     "${CMAKE_CURRENT_SOURCE_DIR}/[0-9][0-9]_*")
list(SORT example_dirs)

foreach(dir IN LISTS example_dirs)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${dir}/CMakeLists.txt")
        add_subdirectory(${dir})
    endif()
endforeach()
