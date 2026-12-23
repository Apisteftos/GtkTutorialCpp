cmake_minimum_required(VERSION 3.25)
project(css_and_themes LANGUAGES CXX)

include(${CMAKE_CURRENT_SOURCE_DIR}/../common/GtkTutorial.cmake)

add_tutorial_example(css_and_themes main.cpp)
