cmake_minimum_required(VERSION 3.25)
project(menus_and_dialogs LANGUAGES CXX)

include(${CMAKE_CURRENT_SOURCE_DIR}/../common/GtkTutorial.cmake)

enable_testing()

add_tutorial_example(menus_and_dialogs main.cpp text_stats.hpp)

# Counting lines and words does not need a window, so it has its own test.
add_tutorial_test(text_stats_test text_stats_test.cpp)
