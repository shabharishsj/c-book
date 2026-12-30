cmake_minimum_required(VERSION 3.21)
project(clamp VERSION 1.0.0 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
add_compile_options(-Wall -Wextra -Wpedantic)

add_library(clamp ex4-clamp.c)
add_library(clamp::clamp ALIAS clamp)
target_include_directories(clamp PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>)

add_executable(demo ex4.c)
target_link_libraries(demo PRIVATE clamp)

install(TARGETS clamp demo EXPORT clamp-targets)
install(DIRECTORY include/ DESTINATION include)
install(EXPORT clamp-targets
    NAMESPACE clamp::
    FILE clamp-config.cmake
    DESTINATION lib/cmake/clamp)
