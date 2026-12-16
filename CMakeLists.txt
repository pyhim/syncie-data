cmake_minimum_required(VERSION 4.4)
project(data LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(data STATIC
        src/classification.cpp
        src/PartitionedFile.cpp
        src/partitioning.cpp
)

target_include_directories(data PUBLIC include)

target_precompile_headers(data PUBLIC
        <vector>
        <filesystem>
        <span>
        <array>
)

add_library(Syncie::data ALIAS data)

