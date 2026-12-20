cmake_minimum_required(VERSION 4.4)
project(syncie-data LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Boost REQUIRED COMPONENTS cobalt asio)
add_library(syncie-data STATIC
        src/classification.cpp
        src/PartitionedFile.cpp
        src/partitioning.cpp
)

target_include_directories(syncie-data PUBLIC include)

target_precompile_headers(syncie-data PUBLIC
        <vector>
        <filesystem>
        <span>
        <array>
)

target_link_libraries(syncie-data PUBLIC
        Boost::asio
        Boost::cobalt
)

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_compile_definitions(syncie-data PRIVATE
            BOOST_ASIO_HAS_IO_URING
    )
    target_link_libraries(syncie-data PRIVATE
            uring
    )
endif()

add_library(Syncie::data ALIAS syncie-data)

