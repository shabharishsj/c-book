add_executable(test_control test-control.c)
target_link_libraries(test_control PRIVATE control)
add_test(NAME control COMMAND test_control)

add_executable(test_data test-data.c)
target_link_libraries(test_data PRIVATE data m)
add_test(NAME data COMMAND test_data)

add_executable(test_server test-server.c)
add_test(NAME server COMMAND test_server $<TARGET_FILE:thermostat>)

add_test(NAME version COMMAND thermostat --version)
set_tests_properties(version PROPERTIES
    PASS_REGULAR_EXPRESSION "^thermostat ${PROJECT_VERSION}, a reading every ${THERMOSTAT_INTERVAL} min")

add_test(NAME refuses_wrong_date COMMAND thermostat -t "2027-02-29 06:00")
set_tests_properties(refuses_wrong_date PROPERTIES WILL_FAIL ON)
