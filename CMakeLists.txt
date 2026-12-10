cmake_minimum_required(VERSION 3.28)
project(CliArguments VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_library(Cli)
target_compile_features(Cli PUBLIC cxx_std_23)
target_sources(Cli
  PUBLIC
    FILE_SET CXX_MODULES FILES
      src/cli_types.cppm
      src/parsed_args.cppm
      src/args_parser.cppm
      src/helpers.cppm
      src/cli.cppm
  PRIVATE
    src/parsed_args.cpp
    src/args_parser.cpp
)
target_compile_options(Cli PRIVATE
  $<$<CXX_COMPILER_ID:Clang,GNU>:-Wall -Wextra -Wpedantic>
)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    option(EXAMPLE "Build example executable" ON)
    option(TESTS "Build test suite" ON)

    if(EXAMPLE)
      add_executable(example
        example/main.cpp
      )
      target_link_libraries(example PRIVATE Cli)
      target_compile_options(example PRIVATE
        $<$<CXX_COMPILER_ID:Clang,GNU>:-Wall -Wextra -Wpedantic>
      )
    endif()

    if(TESTS)
      enable_testing()
      add_executable(unit_tests
        tests/unit_test.cpp
      )
      target_link_libraries(unit_tests PRIVATE Cli)
      target_compile_options(unit_tests PRIVATE
        $<$<CXX_COMPILER_ID:Clang,GNU>:-Wall -Wextra -Wpedantic>
      )
      add_test(NAME CliUnitTests COMMAND unit_tests)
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
