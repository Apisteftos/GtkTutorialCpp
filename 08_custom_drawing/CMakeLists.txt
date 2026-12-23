cmake_minimum_required(VERSION 3.25)
project(custom_drawing LANGUAGES CXX)

include(${CMAKE_CURRENT_SOURCE_DIR}/../common/GtkTutorial.cmake)

enable_testing()

add_tutorial_example(custom_drawing main.cpp chart_data.hpp)

# The data of the chart does not need a window, so it has its own test.
add_tutorial_test(chart_data_test chart_data_test.cpp)
