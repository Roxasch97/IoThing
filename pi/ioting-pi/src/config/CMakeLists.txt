add_library(ioting_config STATIC
    runtime_config.cpp
)

target_include_directories(ioting_config PUBLIC
    ${CMAKE_SOURCE_DIR}/src
)
