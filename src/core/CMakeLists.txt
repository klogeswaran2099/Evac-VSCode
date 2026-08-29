# =============================================================================
# EVAC-SIM Core Library
# =============================================================================
#
# Core infrastructure: types, errors, logging, configuration, parameters, RNG.
#
# This is the foundation that all other modules depend on.
# =============================================================================

add_library(evacsim_core STATIC
    # Headers
    include/core/types.hpp
    include/core/errors.hpp
    include/core/logging.hpp
    include/core/config.hpp
    include/core/params.hpp
    include/core/philox.hpp
    
    # Sources
    src/errors.cpp
    src/logging.cpp
    src/config.cpp
    src/params.cpp
    src/philox.cpp
)

target_include_directories(evacsim_core PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<BUILD_INTERFACE:${CMAKE_SOURCE_DIR}/include>
    $<BUILD_INTERFACE:${CMAKE_BINARY_DIR}/generated>
    $<INSTALL_INTERFACE:include>
)

target_include_directories(evacsim_core PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(evacsim_core PUBLIC
    tomlplusplus::tomlplusplus
    spdlog::spdlog
    Threads::Threads
)

target_compile_features(evacsim_core PUBLIC
    cxx_std_17
)

# Set output directory
set_target_properties(evacsim_core PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_ARCHIVE_OUTPUT_DIRECTORY}
)

# Install rules
install(TARGETS evacsim_core
    ARCHIVE DESTINATION lib
)
