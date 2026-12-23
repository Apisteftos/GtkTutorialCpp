cmake_minimum_required(VERSION 3.25)
project(buttons_and_signals LANGUAGES CXX)

include(${CMAKE_CURRENT_SOURCE_DIR}/../common/GtkTutorial.cmake)

add_tutorial_example(buttons_and_signals main.cpp)
