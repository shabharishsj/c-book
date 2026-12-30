cmake_minimum_required(VERSION 3.25)
project(tank LANGUAGES C)

option(TANK_GALLONS "Print US gallons in place of litres" OFF)

add_executable(tank tank.c level.c)
