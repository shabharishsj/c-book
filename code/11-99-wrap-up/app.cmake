add_executable(thermostat main.c commands.c)
target_link_libraries(thermostat PRIVATE data control)
target_compile_definitions(thermostat
    PRIVATE THERMOSTAT_VERSION="${PROJECT_VERSION}")
