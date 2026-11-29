cmake_minimum_required(VERSION 3.20)
project(cfdforge_engine VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CFDFORGE_SDK_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../sdk/cpp/include")

option(CFDFORGE_BUILD_TESTS "Build the C++ engine tests" ON)

add_subdirectory(src)
add_subdirectory(apps/engine)

if(CFDFORGE_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
