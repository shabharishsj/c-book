cmake_minimum_required(VERSION 3.21)
project(station VERSION 1.2 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_subdirectory(climate)
add_subdirectory(app)
