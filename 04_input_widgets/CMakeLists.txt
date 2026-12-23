cmake_minimum_required(VERSION 3.25)
project(input_widgets LANGUAGES CXX)

include(${CMAKE_CURRENT_SOURCE_DIR}/../common/GtkTutorial.cmake)

enable_testing()

add_tutorial_example(input_widgets main.cpp validation.hpp)

# The validation rules do not need a window, so they have their own test.
add_tutorial_test(validation_test validation_test.cpp)
