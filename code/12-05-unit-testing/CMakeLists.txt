cmake_minimum_required(VERSION 3.21)
project(duration LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

enable_testing()

foreach(name duration)
    add_executable(test_${name} test_${name}.c ${name}.c)
    target_compile_options(test_${name} PRIVATE -Wall -Wextra)
    add_test(NAME ${name} COMMAND test_${name})
endforeach()
