add_library(data src/journal.c src/moment.c src/report.c src/storage.c)
target_include_directories(data PUBLIC include)
target_link_libraries(data
    PUBLIC control
    PRIVATE m)
