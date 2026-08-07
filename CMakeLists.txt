cmake_minimum_required(VERSION 3.15)
project(MyModernApp VERSION 1.0)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(SOURCES 
    ./src/args_parser.cpp
	./src/error_formatter.cpp
	./src/help_formatter.cpp
)

add_library(Cli STATIC ${SOURCES})

target_include_directories(Cli PUBLIC "include/")
target_include_directories(Cli PRIVATE "include/cli/")

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
    option(EXAMPLE ON)

    if(${EXAMPLE})
    add_executable(example 
      example/main.cpp
    )
    target_link_libraries(example PUBLIC Cli)
    endif()
    if(NOT EXISTS "${CMAKE_SOURCE_DIR}/compile_commands.json")
        execute_process(
            COMMAND ${CMAKE_COMMAND} -E create_symlink
                "${CMAKE_BINARY_DIR}/compile_commands.json"
                "${CMAKE_SOURCE_DIR}/compile_commands.json"
        )
        message(STATUS "Created symlink: ${CMAKE_SOURCE_DIR}/compile_commands.json -> ${CMAKE_BINARY_DIR}/compile_commands.json")
    endif()
endif()
