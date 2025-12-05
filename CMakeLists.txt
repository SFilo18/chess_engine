cmake_minimum_required(VERSION 3.10)

project(stonkfish LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Common sources for both binaries
set(STONKFISH_SOURCES
    board.cpp
    move.cpp
    movegen.cpp
    eval.cpp
    pieces.cpp
)

# Main engine
add_executable(stonkfish
    main.cpp
    ${STONKFISH_SOURCES}
)

# Random-move player
add_executable(random_player
    random_player.cpp
    ${STONKFISH_SOURCES}
)
