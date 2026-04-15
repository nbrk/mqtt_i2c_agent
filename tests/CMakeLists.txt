link_libraries(sensor_core)

add_executable(test_basic test_basic.c)
add_test(NAME test_basic COMMAND test_basic)
