cmake_minimum_required(VERSION 3.20)

project(ioting_pi VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(IOTING_ENABLE_WARNINGS "Enable strict compiler warnings" ON)

if(IOTING_ENABLE_WARNINGS)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        add_compile_options(-Wall -Wextra -Wpedantic)
    elseif(MSVC)
        add_compile_options(/W4)
    endif()
endif()

add_executable(ioting-agent
    src/main.cpp
    src/sensor/bme280_sysfs_reader.cpp
)

target_include_directories(ioting-agent
    PRIVATE
        src
)

install(TARGETS ioting-agent RUNTIME DESTINATION bin)
