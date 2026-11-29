add_subdirectory(algorithms)

add_library(cfdforge_numeric STATIC
    solver/diffusion_solver.cpp
    plugin/plugin_loader.cpp
    plugin/model_loader.cpp
)

target_include_directories(cfdforge_numeric
    PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}"
    PUBLIC "${CFDFORGE_SDK_INCLUDE_DIR}"
)

target_link_libraries(cfdforge_numeric PUBLIC cfdforge_algorithms PRIVATE ${CMAKE_DL_LIBS})
target_compile_features(cfdforge_numeric PUBLIC cxx_std_17)

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(cfdforge_numeric PRIVATE -Wall -Wextra -Wpedantic)
endif()
