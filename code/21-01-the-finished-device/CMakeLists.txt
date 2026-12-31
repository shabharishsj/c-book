cmake_minimum_required(VERSION 3.25)
project(fridge_guard VERSION 1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
add_compile_options(-Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror)

# The part that knows no hardware. It is the same for the PC and for the chip.
add_library(guard STATIC app.c alarm.c command.c samples.c settings.c crc16.c print.c ring.c)
target_include_directories(guard PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

if(CMAKE_CROSSCOMPILING)
    # The firmware: the same library, and the real board behind the border.
    add_executable(firmware main.c chip.c chip-wires.c i2c.c startup.c)
    set_target_properties(firmware PROPERTIES SUFFIX .elf C_EXTENSIONS ON
        LINK_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/chip.ld)
    target_link_libraries(firmware PRIVATE guard)
    target_link_options(firmware PRIVATE -nostartfiles --specs=nano.specs --specs=nosys.specs
        -T ${CMAKE_CURRENT_SOURCE_DIR}/chip.ld -Wl,--gc-sections -Wl,--print-memory-usage)
else()
    # The PC: the tests, and the test bench.
    enable_testing()
    foreach(name ring alarm command settings app)
        add_executable(test-${name} test-${name}.c board-fake.c)
        target_link_libraries(test-${name} PRIVATE guard)
        add_test(NAME ${name} COMMAND test-${name})
    endforeach()
    add_executable(bench bench.c)
    set_target_properties(bench PROPERTIES C_EXTENSIONS ON)
endif()
