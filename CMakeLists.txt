cmake_minimum_required(VERSION 3.10)
project(Cherry6502)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_library(ch6502
    src/cpu.cpp
    src/bus.cpp
    src/ram.cpp
)

target_include_directories(ch6502
    PUBLIC 
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

if(CMAKE_PROJECT_NAME STREQUAL PROJECT_NAME)
    add_executable(functional tests/functional.cpp)
    target_link_libraries(functional ch6502)

    add_executable(interrupt tests/interrupt.cpp)
    target_link_libraries(interrupt ch6502)

    add_executable(cycle tests/cycle.cpp)
    target_link_libraries(cycle ch6502)
endif()