cmake_minimum_required(VERSION 3.21)
project(clamp_user LANGUAGES C)

find_package(clamp REQUIRED)

add_executable(clamp_user ex4.c)
target_link_libraries(clamp_user PRIVATE clamp::clamp)
