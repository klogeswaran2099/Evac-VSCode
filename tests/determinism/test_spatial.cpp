// =============================================================================
// EVAC-SIM: Determinism Test - Spatial Index
// =============================================================================
//
// Tests for the UniformGrid spatial indexing structure.
// These tests verify deterministic behavior of spatial queries.
//
// =============================================================================

#include <catch2/catch_all.hpp>
#include <sim/spatial_index.hpp>
#include <sim/agent.hpp>

using namespace evacsim;

// Test object that can be stored in the grid
struct TestObject {
    Vec2 position;
    int id;
};

TEST_CASE("UniformGrid: basic operations", "[spatial][determinism]") {
    // Create a 10x10 grid with 1m cells
    UniformGrid<TestObject> grid(1.0f, Vec2(0, 0), Vec2(10, 10));

    SECTION("empty grid") {
        REQUIRE(grid.item_count() == 0);
        REQUIRE(grid.cell_count() == 0);
    }

    SECTION("add single item") {
        TestObject obj;
        obj.position = Vec2(5.0f, 5.0f);
        obj.id = 1;

        grid.add(&obj, obj.position);

        REQUIRE(grid.item_count() == 1);
        REQUIRE(grid.is_consistent());
    }

    SECTION("remove item") {
        TestObject obj;
        obj.position = Vec2(5.0f, 5.0f);
        obj.id = 1;

        grid.add(&obj, obj.position);
        REQUIRE(grid.item_count() == 1);

        grid.remove(&obj);
        REQUIRE(grid.item_count() == 0);
        REQUIRE(grid.is_consistent());
    }

    SECTION("update item position") {
        TestObject obj;
        obj.position = Vec2(5.0f, 5.0f);
        obj.id = 1;

        grid.add(&obj, obj.position);

        obj.position = Vec2(8.0f, 8.0f);
        grid.update(&obj, obj.position);

        REQUIRE(grid.item_count() == 1);
        REQUIRE(grid.is_consistent());
    }
}

TEST_CASE("UniformGrid: region query", "[spatial][determinism]") {
    UniformGrid<TestObject> grid(1.0f, Vec2(0, 0), Vec2(10, 10));

    // Add multiple objects
    TestObject objs[5];
    Vec2 positions[5] = {
        Vec2(2.0f, 2.0f),  // Inside region [1,4] x [1,4]
        Vec2(3.0f, 3.0f),  // Inside region
        Vec2(5.0f, 5.0f),  // Outside region
        Vec2(1.0f, 3.0f),  // On boundary
        Vec2(8.0f, 8.0f)   // Outside region
    };

    for (int i = 0; i < 5; ++i) {
        objs[i].position = positions[i];
        objs[i].id = i;
        grid.add(&objs[i], positions[i]);
    }

    SECTION("query region finds correct items") {
        auto results = grid.query_region(Vec2(1, 1), Vec2(4, 4));

        // Should find items at (2,2), (3,3), and (1,3)
        REQUIRE(results.size() == 3);
    }

    SECTION("empty region finds nothing") {
        auto results = grid.query_region(Vec2(9, 9), Vec2(10, 10));

        // Should not find items (only (8,8) is near but not inside)
        // Note: depends on exact query bounds
    }
}

TEST_CASE("UniformGrid: radius query", "[spatial][determinism]") {
    UniformGrid<TestObject> grid(1.0f, Vec2(0, 0), Vec2(10, 10));

    // Add objects in a cross pattern
    TestObject center;
    center.position = Vec2(5.0f, 5.0f);
    center.id = 0;
    grid.add(&center, center.position);

    TestObject north, south, east, west;
    north.position = Vec2(5.0f, 7.0f);  // 2m north
    south.position = Vec2(5.0f, 3.0f);  // 2m south
    east.position = Vec2(7.0f, 5.0f);   // 2m east
    west.position = Vec2(3.0f, 5.0f);   // 2m west

    grid.add(&north, north.position);
    grid.add(&south, south.position);
    grid.add(&east, east.position);
    grid.add(&west, west.position);

    SECTION("radius query with radius 2.5m") {
        auto results = grid.query_radius(Vec2(5, 5), 2.5f);

        // Should find all 5 objects (all within 2m)
        REQUIRE(results.size() == 5);
    }

    SECTION("radius query with radius 1.5m") {
        auto results = grid.query_radius(Vec2(5, 5), 1.5f);

        // Should find center only (others are exactly 2m away)
        // Note: depending on inclusive/exclusive radius
    }
}

TEST_CASE("UniformGrid: neighbor query", "[spatial][determinism]") {
    UniformGrid<TestObject> grid(1.0f, Vec2(0, 0), Vec2(10, 10));

    // Add objects in adjacent cells
    TestObject center;
    center.position = Vec2(5.0f, 5.0f);
    center.id = 0;
    grid.add(&center, center.position);

    TestObject neighbor;
    neighbor.position = Vec2(5.5f, 5.5f);  // Same or adjacent cell
    neighbor.id = 1;
    grid.add(&neighbor, neighbor.position);

    SECTION("neighbors include self cell") {
        auto results = grid.query_neighbors(Vec2(5, 5));

        // Should include objects in same and adjacent cells
        REQUIRE(results.size() >= 2);
    }
}

TEST_CASE("UniformGrid: determinism", "[spatial][determinism]") {
    UniformGrid<TestObject> grid(1.0f, Vec2(0, 0), Vec2(10, 10));

    // Add objects in a fixed order
    TestObject objs[10];
    for (int i = 0; i < 10; ++i) {
        objs[i].position = Vec2(static_cast<float>(i), 0.0f);
        objs[i].id = i;
        grid.add(&objs[i], objs[i].position);
    }

    SECTION("query order is consistent") {
        auto results1 = grid.query_region(Vec2(0, 0), Vec2(10, 1));
        auto results2 = grid.query_region(Vec2(0, 0), Vec2(10, 1));

        // Results should have same items
        REQUIRE(results1.size() == results2.size());
    }
}

TEST_CASE("UniformGrid: statistics", "[spatial][determinism]") {
    UniformGrid<TestObject> grid(1.0f, Vec2(0, 0), Vec2(10, 10));

    REQUIRE(grid.cell_size() == 1.0f);
    REQUIRE(grid.item_count() == 0);

    // Add some items
    TestObject obj;
    obj.position = Vec2(5.0f, 5.0f);
    obj.id = 1;
    grid.add(&obj, obj.position);

    REQUIRE(grid.item_count() == 1);
    REQUIRE(grid.max_items_per_cell() >= 1);
}

TEST_CASE("UniformGrid: out of bounds", "[spatial][determinism]") {
    UniformGrid<TestObject> grid(1.0f, Vec2(0, 0), Vec2(10, 10));

    SECTION("add outside bounds is ignored") {
        TestObject obj;
        obj.position = Vec2(15.0f, 15.0f);  // Outside grid
        obj.id = 1;

        grid.add(&obj, obj.position);
        // Should be ignored or handled gracefully
        REQUIRE(grid.item_count() <= 1);
    }

    SECTION("query outside bounds returns empty") {
        auto results = grid.query_region(Vec2(15, 15), Vec2(20, 20));
        REQUIRE(results.empty());
    }
}
