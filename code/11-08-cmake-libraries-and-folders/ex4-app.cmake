add_executable(words ex4.c)
target_link_libraries(words PRIVATE text)

add_executable(longest ex4-longest.c)
target_link_libraries(longest PRIVATE text)
