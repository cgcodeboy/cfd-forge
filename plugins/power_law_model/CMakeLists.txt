set(CFDFORGE_SDK_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../sdk/cpp/include")

add_library(cfdforge_power_law_model MODULE
    src/plugin.cpp
)

target_include_directories(cfdforge_power_law_model PRIVATE
    "${CFDFORGE_SDK_DIR}"
)

set_target_properties(cfdforge_power_law_model PROPERTIES
    PREFIX ""
    OUTPUT_NAME "power_law_model"
    CXX_VISIBILITY_PRESET hidden
)
