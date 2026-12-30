cmake_minimum_required(VERSION 3.21)
project(station LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_library(climate climate.c)
target_link_libraries(climate PRIVATE m)

add_executable(station station.c)
target_link_libraries(station PRIVATE climate)
