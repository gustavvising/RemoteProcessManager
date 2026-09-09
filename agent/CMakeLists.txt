cmake_minimum_required(VERSION 3.20)

project(RpmAgent)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Boost REQUIRED)
find_package(OpenSSL REQUIRED)
find_package(yaml-cpp CONFIG REQUIRED)

add_executable(RpmAgent
    src/main.cpp
    src/process/ProcessManager.cpp
    src/network/WebSocketClient.cpp
	src/utils/StringUtils.cpp
)

target_include_directories(RpmAgent
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(RpmAgent
    PRIVATE
        OpenSSL::SSL
        OpenSSL::Crypto
        yaml-cpp::yaml-cpp
)

add_custom_command(TARGET RpmAgent POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/config.yaml"
        "$<TARGET_FILE_DIR:RpmAgent>/config.yaml"
)

add_custom_command(TARGET RpmAgent POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/certs"
        "$<TARGET_FILE_DIR:RpmAgent>/certs"
)