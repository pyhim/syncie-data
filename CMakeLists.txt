cmake_minimum_required(VERSION 4.4)
project(data LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(data STATIC
        src/classification.cpp
        src/ContentDefinedPartitioner.cpp
)

target_include_directories(data PUBLIC include)

add_library(Syncie::data ALIAS data)

