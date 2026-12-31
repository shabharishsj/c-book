add_library(control src/device.c src/history.c src/ring.c)
target_include_directories(control PUBLIC include)
target_compile_definitions(control
    PUBLIC THERMOSTAT_INTERVAL=${THERMOSTAT_INTERVAL})
