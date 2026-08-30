# =============================================================================
# EVAC-SIM Simulation Library
# =============================================================================

add_library(evacsim_sim STATIC
    # Agent and simulation
    include/sim/agent.hpp
    include/sim/replay.hpp
    include/sim/spatial_index.hpp

    # Placeholders (Phase 3)
    include/sim/behavior.hpp
    include/sim/contact.hpp
    include/sim/flow_field.hpp
    include/sim/integration.hpp
    include/sim/orca.hpp
    include/sim/spatial_hash.hpp
    include/sim/stairs.hpp
)

target_include_directories(evacsim_sim PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<BUILD_INTERFACE:${CMAKE_SOURCE_DIR}/include>
    $<BUILD_INTERFACE:${CMAKE_BINARY_DIR}/generated>
    $<INSTALL_INTERFACE:include>
)

target_link_libraries(evacsim_sim PUBLIC
    evacsim_core
    evacsim_building
)

target_compile_features(evacsim_sim PUBLIC
    cxx_std_17
)

# Determinism flags (from parent CMakeLists)
target_compile_options(evacsim_sim PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang,AppleClang>:-fno-fast-math -ffp-contract=off -fno-associative-math>
)

set_target_properties(evacsim_sim PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_ARCHIVE_OUTPUT_DIRECTORY}
)

install(TARGETS evacsim_sim ARCHIVE DESTINATION lib)
