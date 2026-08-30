# =============================================================================
# EVAC-SIM Hydraulic Library
# =============================================================================

add_library(evacsim_hydraulic STATIC
    src/hydraulic.cpp
    include/hydraulic/network.hpp
    include/hydraulic/purser.hpp
    include/hydraulic/queue_sim.hpp
    include/hydraulic/safety_factor.hpp
    include/hydraulic/transitions.hpp
)

target_include_directories(evacsim_hydraulic PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<BUILD_INTERFACE:${CMAKE_SOURCE_DIR}/include>
    $<BUILD_INTERFACE:${CMAKE_BINARY_DIR}/generated>
    $<INSTALL_INTERFACE:include>
)

target_link_libraries(evacsim_hydraulic PUBLIC
    evacsim_core
    evacsim_building
)

target_compile_features(evacsim_hydraulic PUBLIC
    cxx_std_17
)

set_target_properties(evacsim_hydraulic PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_ARCHIVE_OUTPUT_DIRECTORY}
)

install(TARGETS evacsim_hydraulic ARCHIVE DESTINATION lib)
