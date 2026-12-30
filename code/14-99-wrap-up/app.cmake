add_executable(thermostat main.c commands.c recorder.c)
target_link_libraries(thermostat PRIVATE data control support)
target_compile_definitions(thermostat
    PRIVATE THERMOSTAT_VERSION="${PROJECT_VERSION}")
