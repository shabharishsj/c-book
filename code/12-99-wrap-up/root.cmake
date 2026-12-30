cmake_minimum_required(VERSION 3.25)
project(thermostat VERSION 8.0.0 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
add_compile_options(-Wall -Wextra -Wpedantic -Wshadow)

set(THERMOSTAT_INTERVAL 10 CACHE STRING "Minutes between two readings (1-60)")

option(THERMOSTAT_ANALYZE "Examine each file with cppcheck while building" OFF)
if(THERMOSTAT_ANALYZE)
    set(CMAKE_C_CPPCHECK cppcheck --quiet --enable=warning)
endif()

add_subdirectory(control)

if(CMAKE_CROSSCOMPILING)
    message(STATUS "Building only the library control for ${CMAKE_SYSTEM_PROCESSOR}")
    return()
endif()

add_subdirectory(support)
add_subdirectory(data)
add_subdirectory(app)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
