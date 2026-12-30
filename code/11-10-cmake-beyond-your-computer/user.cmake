cmake_minimum_required(VERSION 3.21)
project(user LANGUAGES C)

find_package(checksum REQUIRED)

add_executable(user sum.c)
target_link_libraries(user PRIVATE checksum::checksum)
