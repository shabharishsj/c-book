cmake_minimum_required(VERSION 3.21)
project(player LANGUAGES C)

find_package(PkgConfig REQUIRED)
pkg_check_modules(BEEP REQUIRED IMPORTED_TARGET beep)

add_executable(player player.c)
target_link_libraries(player PRIVATE PkgConfig::BEEP)
