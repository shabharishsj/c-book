cmake_minimum_required(VERSION 3.21)
project(checksum VERSION 1.2.0 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_library(checksum checksum.c)
add_library(checksum::checksum ALIAS checksum)
target_include_directories(checksum PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>)

add_executable(sum sum.c)
target_link_libraries(sum PRIVATE checksum)

install(TARGETS checksum sum EXPORT checksum-targets)
install(DIRECTORY include/ DESTINATION include)
install(EXPORT checksum-targets
    NAMESPACE checksum::
    FILE checksum-config.cmake
    DESTINATION lib/cmake/checksum)
