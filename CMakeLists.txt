cmake_minimum_required(VERSION 3.16)
project(snake C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

find_package(SDL3 REQUIRED CONFIG REQUIRED COMPONENTS SDL3)

include_directories(${CMAKE_SOURCE_DIR}/include)

add_library(snake_core STATIC
    src/circular_queue.c
    src/game.c
    src/ai.c
)

add_executable(snake_person src/person/snake_ui.c src/sdl_game.c)
target_link_libraries(snake_person PRIVATE snake_core SDL3::SDL3)

add_executable(snake_machine src/machine/snake_ui.c src/sdl_game.c)
target_link_libraries(snake_machine PRIVATE snake_core SDL3::SDL3)

add_executable(snake_person_console src/person/snake.c)
target_link_libraries(snake_person_console PRIVATE snake_core)

add_executable(snake_machine_console src/machine/snake.c)
target_link_libraries(snake_machine_console PRIVATE snake_core)

set_target_properties(snake_person snake_machine snake_person_console snake_machine_console
    PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)
