cmake_minimum_required(VERSION 3.25)
project(css_and_themes LANGUAGES CXX)

include(${CMAKE_CURRENT_SOURCE_DIR}/../common/GtkTutorial.cmake)

enable_testing()

add_tutorial_example(css_and_themes main.cpp)

# The colours of all themes are checked without a window.
# The test reads the same generated style sheet as the program.
add_tutorial_test(themes_test themes_test.cpp)
target_include_directories(themes_test PRIVATE
    "${TUTORIAL_COMMON_DIR}"
    "${CMAKE_CURRENT_BINARY_DIR}/generated")
