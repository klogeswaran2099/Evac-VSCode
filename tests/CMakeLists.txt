# =============================================================================
# EVAC-SIM Test Suite
# =============================================================================

include(Catch)

# =============================================================================
# DETERMINISM TESTS (Phase 1 - CRITICAL)
# =============================================================================

add_executable(determinism_tests
    determinism/test_philox.cpp
    determinism/test_streams.cpp
    determinism/test_replay.cpp
    determinism/test_spatial.cpp
)

target_link_libraries(determinism_tests PRIVATE
    evacsim_core
    evacsim_building
    evacsim_sim
    Catch2::Catch2WithMain
)

target_include_directories(determinism_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/src
)

catch_discover_tests(determinism_tests
    TEST_PREFIX "determinism."
    PROPERTIES
        LABELS "determinism"
)

# =============================================================================
# UNIT TESTS (Phase 1+)
# =============================================================================

add_executable(unit_tests
    unit/test_types.cpp
    unit/test_params.cpp
    unit/test_building.cpp
)

target_link_libraries(unit_tests PRIVATE
    evacsim_core
    evacsim_building
    evacsim_sim
    Catch2::Catch2WithMain
)

target_include_directories(unit_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/src
)

catch_discover_tests(unit_tests
    TEST_PREFIX "unit."
    PROPERTIES
        LABELS "unit"
)

# =============================================================================
# INTEGRATION TESTS (Phase 1+)
# =============================================================================

add_executable(integration_tests
    integration/test_building_integration.cpp
)

target_link_libraries(integration_tests PRIVATE
    evacsim_core
    evacsim_building
    evacsim_sim
    Catch2::Catch2WithMain
)

target_include_directories(integration_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/src
)

catch_discover_tests(integration_tests
    TEST_PREFIX "integration."
    PROPERTIES
        LABELS "integration"
)

# =============================================================================
# GOLDEN TESTS (SFPE Handbook worked examples — Phase 2)
# =============================================================================

add_executable(golden_tests
    golden/golden_example_1.cpp
    golden/golden_example_2_first.cpp
    golden/golden_example_2_second.cpp
    golden/golden_example_2_variants.cpp
    golden/mustfail_v45_table.cpp
    golden/mustfail_v45_stair_flow.cpp
    golden/mustfail_v43_quartic.cpp
)

target_link_libraries(golden_tests PRIVATE
    evacsim_core
    evacsim_hydraulic
    Catch2::Catch2WithMain
)

target_include_directories(golden_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/src
)

catch_discover_tests(golden_tests
    TEST_PREFIX "golden."
    PROPERTIES
        LABELS "golden"
)

# =============================================================================
# ANALYTIC TESTS (mathematical properties — Phase 2+)
# =============================================================================

add_executable(analytic_tests
    analytic/analytic_speed_law.cpp
    analytic/analytic_weidmann.cpp
    analytic/analytic_philox_vectors.cpp
    analytic/analytic_philox_streams.cpp
    analytic/analytic_packing.cpp
    analytic/analytic_contact_stability.cpp
    analytic/analytic_impatience_bounds.cpp
    analytic/analytic_door_rule.cpp
    analytic/analytic_premovement_lognormal.cpp
    analytic/analytic_sleeping_matrix.cpp
)

target_link_libraries(analytic_tests PRIVATE
    evacsim_core
    evacsim_sim
    Catch2::Catch2WithMain
)

target_include_directories(analytic_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/src
)

catch_discover_tests(analytic_tests
    TEST_PREFIX "analytic."
    PROPERTIES
        LABELS "analytic"
)

# =============================================================================
# RiMEA TESTS (European verification standard — Phase 3+)
# =============================================================================

add_executable(rimea_tests
    rimea/rimea_01_corridor_speed.cpp
    rimea/rimea_03_corridor_density.cpp
    rimea/rimea_05_narrowing.cpp
    rimea/rimea_06_t_junction.cpp
    rimea/rimea_08_exit_choice.cpp
    rimea/rimea_11_stair_single.cpp
    rimea/rimea_12_stairwell.cpp
    rimea/rimea_13_mixed_abilities.cpp
    rimea/rimea_14_detection_times.cpp
)

target_link_libraries(rimea_tests PRIVATE
    evacsim_core
    evacsim_sim
    evacsim_hydraulic
    Catch2::Catch2WithMain
)

target_include_directories(rimea_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/src
)

catch_discover_tests(rimea_tests
    TEST_PREFIX "rimea."
    PROPERTIES
        LABELS "rimea"
)

# =============================================================================
# PROPERTY TESTS (invariant-based — Phase 3+)
# =============================================================================

add_executable(property_tests
    property/property_speed_monotonic.cpp
    property/property_weidmann_monotonic.cpp
    property/property_no_nan.cpp
    property/property_agent_conservation.cpp
)

target_link_libraries(property_tests PRIVATE
    evacsim_core
    evacsim_sim
    Catch2::Catch2WithMain
)

target_include_directories(property_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/src
)

catch_discover_tests(property_tests
    TEST_PREFIX "property."
    PROPERTIES
        LABELS "property"
)

# =============================================================================
# Copy params and examples to build for tests
# =============================================================================

file(COPY ${CMAKE_SOURCE_DIR}/params DESTINATION ${CMAKE_CURRENT_BINARY_DIR})
file(COPY ${CMAKE_SOURCE_DIR}/examples DESTINATION ${CMAKE_CURRENT_BINARY_DIR})
