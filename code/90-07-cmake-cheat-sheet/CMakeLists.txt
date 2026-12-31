cmake_minimum_required(VERSION 3.21)
project(average VERSION 1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)                     # -std=c17 and not gnu17
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)           # for the editor

add_compile_options(-Wall -Wextra -Wpedantic)
option(SANITIZE "Build with sanitizers" OFF)
if(SANITIZE)
    add_compile_options(-fsanitize=address,undefined)
    add_link_options(-fsanitize=address,undefined)
endif()

add_library(stats STATIC stats.c)               # everything except main
target_include_directories(stats PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(stats PUBLIC m)           # the library of math.h

add_executable(average main.c)
target_link_libraries(average PRIVATE stats)

enable_testing()
add_executable(test-stats test-stats.c)
target_link_libraries(test-stats PRIVATE stats)
add_test(NAME stats COMMAND test-stats)
