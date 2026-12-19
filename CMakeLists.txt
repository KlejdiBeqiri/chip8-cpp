cmake_minimum_required(VERSION 3.16)
project(chip8 CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SDL2 REQUIRED)

add_executable(chip8 main.cpp)

if(TARGET SDL2::SDL2main)
    target_link_libraries(chip8 PRIVATE SDL2::SDL2main SDL2::SDL2)
elseif(TARGET SDL2::SDL2)
    target_link_libraries(chip8 PRIVATE SDL2::SDL2)
else()
    target_include_directories(chip8 PRIVATE ${SDL2_INCLUDE_DIRS})
    target_link_libraries(chip8 PRIVATE ${SDL2_LIBRARIES})
endif()