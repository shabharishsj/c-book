cmake_minimum_required(VERSION 3.25)
project(tank LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(TANK_GALLONS "Print US gallons in place of litres" OFF)
set(TANK_LIMIT 90 CACHE STRING "Stop the pump at this level (percent)")

add_library(level level.c)
target_include_directories(level PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(tank tank.c)
target_link_libraries(tank PRIVATE level)
target_compile_definitions(tank PRIVATE TANK_LIMIT=${TANK_LIMIT})
if(TANK_GALLONS)
    target_compile_definitions(tank PRIVATE TANK_GALLONS)
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(test_level test_level.c)
    target_link_libraries(test_level PRIVATE level)
    add_test(NAME level COMMAND test_level)
    add_test(NAME tank_prints COMMAND tank)
    set_tests_properties(tank_prints PROPERTIES
        PASS_REGULAR_EXPRESSION "85 percent")
endif()
