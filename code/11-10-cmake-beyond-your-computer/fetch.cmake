cmake_minimum_required(VERSION 3.21)
project(fetcher LANGUAGES C)

include(FetchContent)
FetchContent_Declare(checksum
    GIT_REPOSITORY https://example.org/checksum.git
    GIT_TAG v1.2.0)
FetchContent_MakeAvailable(checksum)

add_executable(fetcher sum.c)
target_link_libraries(fetcher PRIVATE checksum::checksum)
