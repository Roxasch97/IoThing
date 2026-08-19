add_library(ioting_transport STATIC
    payload_serializer.cpp
    stdout_transport.cpp
)

target_link_libraries(ioting_transport PRIVATE nlohmann_json::nlohmann_json)

target_include_directories(ioting_transport PUBLIC
    ${CMAKE_SOURCE_DIR}/src
)
