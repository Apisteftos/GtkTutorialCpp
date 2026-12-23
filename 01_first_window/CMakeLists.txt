cmake_minimum_required(VERSION 3.25)
project(first_window LANGUAGES CXX)

include(${CMAKE_CURRENT_SOURCE_DIR}/../common/GtkTutorial.cmake)

add_tutorial_example(first_window main.cpp)
