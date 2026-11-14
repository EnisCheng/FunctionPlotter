cmake_minimum_required(VERSION 3.22)

project(FunctionPlotter VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

option(FP_CONSOLE "Build with a console subsystem for diagnostics" OFF)

if(WIN32)
    if(NOT CMAKE_RC_COMPILER)
        get_filename_component(FP_COMPILER_DIR "${CMAKE_CXX_COMPILER}" DIRECTORY)
        find_program(CMAKE_RC_COMPILER NAMES windres
                     HINTS "${FP_COMPILER_DIR}" NO_DEFAULT_PATH)
    endif()
    enable_language(RC)
    set(APP_ICON_PATH "${CMAKE_CURRENT_SOURCE_DIR}/assets/icon.ico")
    configure_file("${CMAKE_CURRENT_SOURCE_DIR}/resources/app.rc.in"
                   "${CMAKE_CURRENT_BINARY_DIR}/app.rc" @ONLY)
endif()

find_package(SFML 3.1 COMPONENTS Graphics Window System REQUIRED)

add_library(functionplotter_core STATIC
    src/App.cpp
    src/Expression.cpp
    src/Graph.cpp
    src/Theme.cpp
    src/Ui.cpp
)

target_include_directories(functionplotter_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(functionplotter_core PUBLIC SFML::Graphics SFML::Window SFML::System)

if(MSVC)
    target_compile_options(functionplotter_core PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(functionplotter_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(FunctionPlotter src/main.cpp)
if(WIN32)
    target_sources(FunctionPlotter PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/app.rc")
endif()
target_link_libraries(FunctionPlotter PRIVATE functionplotter_core)

if(WIN32 AND NOT FP_CONSOLE)
    set_target_properties(FunctionPlotter PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

if(MSVC)
    target_compile_options(FunctionPlotter PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(FunctionPlotter PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Keep the executable self-contained on Windows by copying SFML and all of its
# transitive runtime DLLs next to the executable.
if(WIN32)
    get_filename_component(FP_COMPILER_BIN_DIR "${CMAKE_CXX_COMPILER}" DIRECTORY)
    add_custom_command(TARGET FunctionPlotter POST_BUILD
        COMMAND ${CMAKE_COMMAND}
                "-DFP_EXECUTABLE=$<TARGET_FILE:FunctionPlotter>"
                "-DFP_DESTINATION=$<TARGET_FILE_DIR:FunctionPlotter>"
                "-DFP_COMPILER_BIN_DIR=${FP_COMPILER_BIN_DIR}"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/CopyRuntimeDependencies.cmake"
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${CMAKE_CURRENT_SOURCE_DIR}/assets"
                "$<TARGET_FILE_DIR:FunctionPlotter>/assets"
        VERBATIM
    )
endif()

install(TARGETS FunctionPlotter RUNTIME DESTINATION .)

enable_testing()

add_executable(expression_tests tests/expression_tests.cpp src/Expression.cpp)
target_include_directories(expression_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
if(MSVC)
    target_compile_options(expression_tests PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(expression_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME expression_tests COMMAND expression_tests)
