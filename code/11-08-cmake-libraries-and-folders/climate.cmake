add_library(climate src/climate.c)
target_include_directories(climate PUBLIC include)
target_compile_options(climate PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(climate PRIVATE m)
