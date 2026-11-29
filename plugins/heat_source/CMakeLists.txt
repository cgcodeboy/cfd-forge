set(CFDFORGE_SDK_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../sdk/cpp/include")

add_library(cfdforge_heat_source MODULE
    src/plugin.cpp
)

target_include_directories(cfdforge_heat_source PRIVATE
    "${CFDFORGE_SDK_DIR}"
)

set_target_properties(cfdforge_heat_source PROPERTIES
    PREFIX ""
    OUTPUT_NAME "heat_source"
    CXX_VISIBILITY_PRESET hidden
)
