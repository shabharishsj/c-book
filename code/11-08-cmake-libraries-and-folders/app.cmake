add_executable(station station.c)
target_link_libraries(station PRIVATE climate)
target_compile_options(station PRIVATE -Wall -Wextra -Wpedantic)
