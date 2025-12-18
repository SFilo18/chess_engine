cmake_minimum_required(VERSION 3.10)

project(stonkfish LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Enable BMI2 instructions for PEXT/PDEP (requires Intel Haswell+ or AMD Zen3+)
# This enables fast bit extraction for sliding piece attack lookups
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")

# Common sources for both binaries
set(STONKFISH_SOURCES
    board.cpp
    move.cpp
    movegen.cpp
    eval.cpp
    pieces.cpp
    attacks.cpp
)

# Main engine (file-based)
add_executable(stonkfish
    main.cpp
    ${STONKFISH_SOURCES}
)

# UCI engine (for Lichess bot) - COMMENTED OUT
# add_executable(stonkfish_uci
#     uci_main.cpp
#     ${STONKFISH_SOURCES}
# )

# Random-move player
add_executable(random_player
    random_player.cpp
    ${STONKFISH_SOURCES}
)
