cmake_minimum_required(VERSION 3.25)
project(layouts LANGUAGES CXX)

include(${CMAKE_CURRENT_SOURCE_DIR}/../common/GtkTutorial.cmake)

enable_testing()

add_tutorial_example(layouts main.cpp calculator.hpp)

# The calculator logic does not need a window, so it has its own test.
add_tutorial_test(calculator_test calculator_test.cpp)
