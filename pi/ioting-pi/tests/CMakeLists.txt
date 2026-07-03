add_executable(ioting-tests
    runtime_config_tests.cpp
    bme280_sysfs_reader_tests.cpp
)

target_link_libraries(ioting-tests
    PRIVATE
        GTest::gtest_main
        ioting_config
        ioting_sensor
        stdc++fs
)

include(GoogleTest)
gtest_discover_tests(ioting-tests)