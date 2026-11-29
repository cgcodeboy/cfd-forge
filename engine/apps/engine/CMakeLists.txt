add_executable(cfdforge_engine main.cpp)
target_link_libraries(cfdforge_engine PRIVATE cfdforge_numeric)
target_compile_features(cfdforge_engine PRIVATE cxx_std_17)

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(cfdforge_engine PRIVATE -Wall -Wextra -Wpedantic)
endif()
