cmake_minimum_required(VERSION 3.16)
project(snake C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Find SDL3
find_package(SDL3 REQUIRED CONFIG REQUIRED COMPONENTS SDL3)

# Include directories
include_directories(
    ${CMAKE_SOURCE_DIR}/include
)

# Queue library
add_library(queue STATIC
    include/circular_queue.c
)

# Person mode executable
add_executable(snake_person
    src/person/snake_ui.c
)
target_link_libraries(snake_person PRIVATE queue SDL3::SDL3 m)

# Machine mode executable
add_executable(snake_machine
    src/machine/snake_ui.c
)
target_link_libraries(snake_machine PRIVATE queue SDL3::SDL3 m)

# Set output directory
set_target_properties(snake_person snake_machine
    PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)
