cmake_minimum_required(VERSION 3.15)
project(WiFiHeadphonesDaemon VERSION 0.1.0)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(SRC
    src/main.c
)

add_executable(${PROJECT_NAME} ${SRC})

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

