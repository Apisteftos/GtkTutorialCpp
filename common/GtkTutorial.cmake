# Shared CMake helper for all examples.
# Every example folder includes this file, so each folder also builds on its own.

find_package(PkgConfig REQUIRED)
pkg_check_modules(GTKMM REQUIRED IMPORTED_TARGET gtkmm-4.0>=4.10)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(TUTORIAL_WERROR "Treat compiler warnings as errors" OFF)

set(TUTORIAL_COMMON_DIR "${CMAKE_CURRENT_LIST_DIR}")

# The style sheet is read here and compiled into the program as a string,
# so the program does not need to find style.css at run time.
file(READ "${TUTORIAL_COMMON_DIR}/style.css" TUTORIAL_STYLE_CSS)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
             "${TUTORIAL_COMMON_DIR}/style.css")

# add_tutorial_example(<target> <sources...>)
function(add_tutorial_example target)
    configure_file("${TUTORIAL_COMMON_DIR}/style_css.hpp.in"
                   "${CMAKE_CURRENT_BINARY_DIR}/generated/style_css.hpp" @ONLY)

    add_executable(${target} ${ARGN})
    target_link_libraries(${target} PRIVATE PkgConfig::GTKMM)
    target_include_directories(${target} PRIVATE
        "${TUTORIAL_COMMON_DIR}"
        "${CMAKE_CURRENT_BINARY_DIR}/generated")
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    if(TUTORIAL_WERROR)
        target_compile_options(${target} PRIVATE -Werror)
    endif()
endfunction()

# add_tutorial_test(<target> <sources...>)
# A small test program without GTK. It is run by CTest.
function(add_tutorial_test target)
    add_executable(${target} ${ARGN})
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    if(TUTORIAL_WERROR)
        target_compile_options(${target} PRIVATE -Werror)
    endif()
    add_test(NAME ${target} COMMAND ${target})
endfunction()
