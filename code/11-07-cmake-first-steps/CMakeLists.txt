cmake_minimum_required(VERSION 3.21)
project(garden LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_executable(garden garden.c area.c)
target_compile_options(garden PRIVATE -Wall -Wextra -Wpedantic)
