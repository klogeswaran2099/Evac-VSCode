# =============================================================================
# EVAC-SIM: Building Evacuation Simulator
# =============================================================================
# 
# A high-performance crowd evacuation simulator for performance-based life-safety
# analysis, featuring two coupled engines:
#   - Hydraulic Mode: SFPE network-flow implementation
#   - Steering Mode: Agent-based ORCA simulation
#
# Version: 1.0.0
# Status: Phase 0 - Foundations
# =============================================================================

cmake_minimum_required(VERSION 3.24)
project(evacsim
    VERSION 1.0.0
    DESCRIPTION "Building evacuation simulator with SFPE hydraulic and agent-based steering modes"
    LANGUAGES CXX
)

# =============================================================================
# COMPILER SETTINGS
# =============================================================================

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Determinism flags: no FMA contraction, no fast-math
# These are CRITICAL for bit-exact reproducibility (NFR-01)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-ffp-contract=off -fno-fast-math)
    # Additional warnings for safety-critical code
    add_compile_options(-Wall -Wextra -Wpedantic)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "MSVC")
    add_compile_options(/fp:precise)        # Same as above: no fast-math
    add_compile_options(/W4)                # Enable warnings
    add_compile_options(/permissive-)       # Strict conformance
    add_compile_options(/utf-8)            # UTF-8 source encoding
endif()

# =============================================================================
# OPTIONS
# =============================================================================

option(EVACSIM_BUILD_TESTS     "Build test suite" ON)
option(EVACSIM_BUILD_VIEWER    "Build Three.js viewer (Phase 6)" OFF)
option(EVACSIM_ENABLE_CUDA      "Enable CUDA backend (Phase 7)" OFF)
option(EVACSIM_WERROR           "Treat warnings as errors" OFF)

if(EVACSIM_WERROR)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        add_compile_options(-Werror)
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "MSVC")
        add_compile_options(/WX)
    endif()
endif()

# =============================================================================
# OUTPUT DIRECTORIES
# =============================================================================

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# Export compile_commands.json for IDE support and tooling
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# =============================================================================
# THREADS (must be before subdirectories)
# =============================================================================

find_package(Threads REQUIRED)

# Windows: Threads might not create an imported target if not needed
if(NOT TARGET Threads::Threads)
    add_library(Threads::Threads INTERFACE IMPORTED)
endif()

# =============================================================================
# VERSION CONFIGURATION
# =============================================================================

configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/version.hpp.in
    ${CMAKE_BINARY_DIR}/generated/version.hpp
    @ONLY
)

# =============================================================================
# DEPENDENCIES (FetchContent)
# =============================================================================

include(FetchContent)

# -----------------------------------------------------------------------------
# tomlplusplus - TOML Config Parser
# https://github.com/marzer/tomlplusplus
# -----------------------------------------------------------------------------
FetchContent_Declare(
    tomlplusplus
    GIT_REPOSITORY https://github.com/marzer/tomlplusplus.git
    GIT_TAG        v3.4.0
    GIT_SHALLOW    TRUE
)

# -----------------------------------------------------------------------------
# spdlog - Fast Logging Library
# https://github.com/gabime/spdlog
# -----------------------------------------------------------------------------
FetchContent_Declare(
    spdlog
    GIT_REPOSITORY https://github.com/gabime/spdlog.git
    GIT_TAG        v1.14.1
    GIT_SHALLOW    TRUE
)

# -----------------------------------------------------------------------------
# nlohmann_json - JSON Parser
# https://github.com/nlohmann/json
# -----------------------------------------------------------------------------
FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG        v3.11.3
    GIT_SHALLOW    TRUE
)

# Fetch all dependencies
FetchContent_MakeAvailable(tomlplusplus spdlog nlohmann_json)

# -----------------------------------------------------------------------------
# Catch2 - Unit Testing Framework (only if tests enabled)
# -----------------------------------------------------------------------------

if(EVACSIM_BUILD_TESTS)
    FetchContent_Declare(
        Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG        v3.5.2
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(Catch2)
    list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
endif()

# =============================================================================
# LIBRARY TARGETS
# =============================================================================

add_subdirectory(src/core)
add_subdirectory(src/building)
add_subdirectory(src/hydraulic)
add_subdirectory(src/sim)

# =============================================================================
# EXECUTABLE
# =============================================================================

add_executable(evacsim
    src/tools/cli.cpp
)

target_link_libraries(evacsim PRIVATE
    evacsim_core
    evacsim_building
    evacsim_hydraulic
    evacsim_sim
    spdlog::spdlog
)

target_include_directories(evacsim PRIVATE
    ${CMAKE_BINARY_DIR}/generated
)

# =============================================================================
# TESTS
# =============================================================================

if(EVACSIM_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# =============================================================================
# INSTALLATION (Optional)
# =============================================================================

install(TARGETS evacsim
    RUNTIME DESTINATION bin
)

install(DIRECTORY include/ DESTINATION include)
install(DIRECTORY params/ DESTINATION params)

# =============================================================================
# BUILD SUMMARY
# =============================================================================

message(STATUS "")
message(STATUS "========================================")
message(STATUS "EVAC-SIM ${PROJECT_VERSION} Build Configuration")
message(STATUS "========================================")
message(STATUS "C++ Standard:    ${CMAKE_CXX_STANDARD}")
message(STATUS "Build type:      ${CMAKE_BUILD_TYPE}")
message(STATUS "Generator:       ${CMAKE_GENERATOR}")
message(STATUS "Compiler:        ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
message(STATUS "")
message(STATUS "Options:")
message(STATUS "  Tests:          ${EVACSIM_BUILD_TESTS}")
message(STATUS "  Viewer:         ${EVACSIM_BUILD_VIEWER}")
message(STATUS "  CUDA:           ${EVACSIM_ENABLE_CUDA}")
message(STATUS "  Warnings=error:  ${EVACSIM_WERROR}")
message(STATUS "")
message(STATUS "Determinism:")
message(STATUS "  FP contract:    off (no FMA)")
message(STATUS "  Fast-math:      disabled")
message(STATUS "  RNG:            Philox4x32-10")
message(STATUS "")
message(STATUS "Dependencies:")
message(STATUS "  - toml++:       v3.4.0 (config)")
message(STATUS "  - spdlog:       v1.14.1 (logging)")
message(STATUS "  - nlohmann/json: v3.11.3 (JSON)")
if(EVACSIM_BUILD_TESTS)
message(STATUS "  - Catch2:       v3.5.2 (testing)")
endif()
message(STATUS "")
message(STATUS "Output directories:")
message(STATUS "  Binaries:       ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}")
message(STATUS "  Libraries:      ${CMAKE_LIBRARY_OUTPUT_DIRECTORY}")
message(STATUS "  Archives:       ${CMAKE_ARCHIVE_OUTPUT_DIRECTORY}")
message(STATUS "========================================")
message(STATUS "")
