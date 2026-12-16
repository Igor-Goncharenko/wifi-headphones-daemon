cmake_minimum_required(VERSION 3.15)
project(WiFiHeadphonesDaemon VERSION 0.1.0 LANGUAGES C)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# --- Mongoose library -----------------------------------------------------

if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/libs/mongoose/mongoose.c")
    message(FATAL_ERROR "Mongoose submodule missing. Run: git submodule update --init")
endif()

add_library(mongoose STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/libs/mongoose/mongoose.c
)

target_include_directories(mongoose SYSTEM PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/libs/mongoose
)
target_compile_definitions(mongoose PRIVATE
    _DEFAULT_SOURCE
)
target_compile_options(mongoose PRIVATE
    -w
)

# --- cJSON library --------------------------------------------------------

if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/libs/cJSON/cJSON.c")
    message(FATAL_ERROR "cJSON submodule missing. Run: git submodule update --init")
endif()

add_library(cJSON STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/libs/cJSON/cJSON.c
)

target_include_directories(cJSON SYSTEM PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/libs/cJSON
)
# target_compile_definitions(cJSON PRIVATE
#     _DEFAULT_SOURCE
# )
# target_compile_options(cJSON PRIVATE
#     -w
# )

# --- Main executable ------------------------------------------------------

find_package(Threads REQUIRED)

set(SRC
    src/main.c
    src/app.c
    src/logger.c

    src/control_api/server.c
    src/control_api/router.c
    src/control_api/handlers.c
    src/control_api/dto.c

    src/devices/discovery.c
    src/devices/manager.c
)

add_executable(${PROJECT_NAME} ${SRC})

add_compile_definitions(
    _POSIX_C_SOURCE=200809L
    _GNU_SOURCE
)

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_options(${PROJECT_NAME} PRIVATE
    -Wall
    -Wextra
    -Werror
    $<$<CONFIG:Debug>:-O0 -ggdb>
)

target_compile_definitions(${PROJECT_NAME} PRIVATE
    WHD_VERSION="${PROJECT_VERSION}"
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    mongoose
    cJSON
    Threads::Threads
)

# --- Code quality tooling -------------------------------------------------

file(GLOB_RECURSE TOOLING_SOURCES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/src/*.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/**/*.c
    ${CMAKE_CURRENT_SOURCE_DIR}/include/*.h
    ${CMAKE_CURRENT_SOURCE_DIR}/include/**/*.h
)

find_program(CLANG_FORMAT clang-format)
if(CLANG_FORMAT)
    add_custom_target(format
        COMMAND ${CLANG_FORMAT} -i ${TOOLING_SOURCES}
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        COMMENT "Formatting sources with clang-format"
    )
    add_custom_target(format-check
        COMMAND ${CLANG_FORMAT} --dry-run --Werror ${TOOLING_SOURCES}
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        COMMENT "Checking formatting with clang-format"
    )
endif()

find_program(CLANG_TIDY clang-tidy)
if(CLANG_TIDY)
    add_custom_target(tidy
        COMMAND ${CLANG_TIDY} -p ${CMAKE_BINARY_DIR} ${TOOLING_SOURCES}
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        COMMENT "Running clang-tidy"
    )
endif()
