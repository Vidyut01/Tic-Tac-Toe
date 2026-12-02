cmake_minimum_required(VERSION 3.20)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

project(Tic-Tac-Toe)

# Create an executable named "ttt_server" from the source files
add_executable(ttt_server
    src/main.cpp
    src/handler.cpp
    src/game.cpp
    src/messages.cpp
    src/room.cpp
)

target_include_directories(ttt_server PRIVATE include)

# target_link_libraries(ttt_server PRIVATE )
