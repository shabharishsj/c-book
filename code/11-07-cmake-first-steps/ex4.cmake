cmake_minimum_required(VERSION 3.21)
project(ex4 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_executable(ex4 ex4.c ex4-temperature.c)
target_compile_options(ex4 PRIVATE -Wall -Wextra -Wpedantic)
