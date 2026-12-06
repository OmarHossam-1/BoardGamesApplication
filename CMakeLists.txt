cmake_minimum_required(VERSION 4.0)
project(Framework_Game9)

set(CMAKE_CXX_STANDARD 14)

include_directories(.)

add_executable(Framework_Game9
        BoardGame_Framework.h
        main.cpp
        XO-Windows.cpp
        XO_Game.cpp
        XO_Game.h)
