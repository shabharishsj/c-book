cmake_minimum_required(VERSION 3.21)
project(notes LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(NOTES_ANALYZE "Examine each file while building" OFF)
if(NOTES_ANALYZE)
    set(CMAKE_C_CPPCHECK cppcheck --quiet --enable=warning)
    add_compile_options(-fanalyzer)
endif()

add_library(notes notes.c)
