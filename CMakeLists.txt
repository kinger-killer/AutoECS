cmake_minimum_required(VERSION 3.20)

project(AutoECS LANGUAGES CXX)

add_library(AutoECS INTERFACE)
add_library(AutoECS::AutoECS ALIAS AutoECS)

target_include_directories(AutoECS INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(AutoECS INTERFACE cxx_std_17)