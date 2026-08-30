# =============================================================================
# EVAC-SIM Building Library
# =============================================================================

add_library(evacsim_building STATIC
    # Headers
    include/building/geometry.hpp
    include/building/floor.hpp
    include/building/building.hpp
    include/building/schema.hpp
    include/building/loader.hpp
    include/building/navgraph.hpp
    include/building/reachability.hpp

    # Sources
    src/building.cpp
    src/navgraph.cpp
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

# Determinism flags (from parent CMakeLists)
target_compile_options(evacsim_building PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang,AppleClang>:-fno-fast-math -ffp-contract=off -fno-associative-math>
)

set_target_properties(evacsim_building PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_ARCHIVE_OUTPUT_DIRECTORY}
)

install(TARGETS evacsim_building ARCHIVE DESTINATION lib)
