cmake_minimum_required(VERSION 3.21)
project(ex1 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_executable(ex1 ex1.c)
target_compile_options(ex1 PRIVATE -Wall -Wextra -Wpedantic)
target_compile_definitions(ex1 PRIVATE GARDEN_VERSION="1.4")
