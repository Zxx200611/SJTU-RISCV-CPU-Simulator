cmake_minimum_required(VERSION 3.16)

project(riscv_cpu_simulator LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(riscv_cpu_simulator
    src/main.cpp
)

target_include_directories(riscv_cpu_simulator
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

if(MSVC)
    target_compile_options(riscv_cpu_simulator PRIVATE /W4)
else()
    target_compile_options(riscv_cpu_simulator PRIVATE -Wall -Wextra -Wpedantic)
endif()

