add_library(ioting_sensor STATIC
    bme280_sysfs_reader.cpp
)

target_include_directories(ioting_sensor PUBLIC
    ${CMAKE_SOURCE_DIR}/src
)
