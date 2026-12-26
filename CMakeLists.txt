cmake_minimum_required(VERSION 4.4)
project(syncie-data LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

enable_testing()

find_package(Boost QUIET COMPONENTS cobalt asio)

if(NOT Boost_FOUND)
    include(FetchContent)

    # 2. Tell Boost's CMake build to only configure/compile what you need
    set(BOOST_INCLUDE_LIBRARIES asio cobalt CACHE STRING "" FORCE)
    set(BOOST_ENABLE_CMAKE ON CACHE BOOL "" FORCE)

    FetchContent_Declare(
            Boost
            URL https://github.com/boostorg/boost/releases/download/boost-1.93.0/boost-1.93.0-cmake.tar.xz
            DOWNLOAD_EXTRACT_TIMESTAMP ON
    )
    FetchContent_MakeAvailable(Boost)
endif()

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

add_executable(unit_tests
        test/partitioning_test.cpp
)

target_link_libraries(unit_tests PRIVATE
        Syncie::data
        Catch2::Catch2WithMain
)

find_package(Catch2 3 QUIET)

if(NOT Catch2_FOUND)
    include(FetchContent)
    FetchContent_Declare(
            Catch2
            GIT_REPOSITORY https://github.com/catchorg/Catch2.git
            GIT_TAG        v3.8.1
    )
    FetchContent_MakeAvailable(Catch2)
    # Needed so include(Catch) works when fetched via FetchContent
    list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
endif()

include(Catch)
catch_discover_tests(unit_tests)

