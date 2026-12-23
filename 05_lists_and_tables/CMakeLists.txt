cmake_minimum_required(VERSION 3.25)
project(lists_and_tables LANGUAGES CXX)

include(${CMAKE_CURRENT_SOURCE_DIR}/../common/GtkTutorial.cmake)

add_tutorial_example(lists_and_tables main.cpp)
