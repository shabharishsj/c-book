cmake_minimum_required(VERSION 3.25)
project(bar LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
add_compile_options(-Wall -Wextra -Wpedantic)

set(BAR_WIDTH 20 CACHE STRING "Width of the bar in characters")

add_library(bar ex4-bar.c)
target_include_directories(bar PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(ex4 ex4.c)
target_link_libraries(ex4 PRIVATE bar)
target_compile_definitions(ex4 PRIVATE BAR_WIDTH=${BAR_WIDTH})

include(CTest)
if(BUILD_TESTING)
    add_executable(test_bar ex4-test.c)
    target_link_libraries(test_bar PRIVATE bar)
    add_test(NAME bar COMMAND test_bar)
endif()
