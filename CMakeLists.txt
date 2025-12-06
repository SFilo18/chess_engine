cmake_minimum_required(VERSION 3.10)

project(stonkfish LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(stonkfish
    main.cpp
    board.cpp
    move.cpp
    movegen.cpp
    eval.cpp
    pieces.cpp
    openings.cpp
)