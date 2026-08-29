# =============================================================================
# EVAC-SIM Building Library
# =============================================================================

add_library(evacsim_building STATIC
    include/building/building.hpp
    include/building/geometry.hpp
    include/building/navgraph.hpp
    include/building/reachability.hpp
    include/building/schema.hpp
)

target_include_directories(evacsim_building PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<BUILD_INTERFACE:${CMAKE_SOURCE_DIR}/include>
    $<BUILD_INTERFACE:${CMAKE_BINARY_DIR}/generated>
    $<INSTALL_INTERFACE:include>
)

target_link_libraries(evacsim_building PUBLIC
    evacsim_core
)

target_compile_features(evacsim_building PUBLIC
    cxx_std_17
)

set_target_properties(evacsim_building PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_ARCHIVE_OUTPUT_DIRECTORY}
)

install(TARGETS evacsim_building ARCHIVE DESTINATION lib)
