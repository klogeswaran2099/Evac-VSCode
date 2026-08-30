// =============================================================================
// EVAC-SIM: Integration Tests - Building Model
// =============================================================================

#include <catch2/catch_test_macros.hpp>
#include <building/building.hpp>
#include <building/floor.hpp>
#include <building/geometry.hpp>
#include <building/schema.hpp>

using namespace evacsim;

TEST_CASE("Building: simple office floor", "[integration][building]") {
    // Create a simple single-floor office building
    Building building;
    building.set_name("Simple Office");
    building.add_floor(0, 3.0f);

    Floor* floor = building.floor(0);

    // Add room 1: Main office
    Room room1;
    room1.id = 1;
    room1.name = "Office";
    room1.capacity = 50;
    room1.geometry = Polygon({
        Vec2(0.0f, 0.0f),
        Vec2(10.0f, 0.0f),
        Vec2(10.0f, 8.0f),
        Vec2(0.0f, 8.0f)
    });
    floor->add_room(std::move(room1));

    // Add room 2: Storage
    Room room2;
    room2.id = 2;
    room2.name = "Storage";
    room2.capacity = 5;
    room2.geometry = Polygon({
        Vec2(10.0f, 0.0f),
        Vec2(15.0f, 0.0f),
        Vec2(15.0f, 4.0f),
        Vec2(10.0f, 4.0f)
    });
    floor->add_room(std::move(room2));

    // Add internal door between rooms
    Door internal_door;
    internal_door.id = 1;
    internal_door.name = "Internal Door";
    internal_door.room_a = 1;
    internal_door.room_b = 2;
    internal_door.width = 1.0f;
    internal_door.line = Line(Point(10.0f, 1.5f), Point(10.0f, 2.5f));
    floor->add_door(std::move(internal_door));

    // Add exit door
    Door exit_door;
    exit_door.id = 2;
    exit_door.name = "Main Exit";
    exit_door.room_a = 1;
    exit_door.is_exit = true;
    exit_door.width = 2.0f;
    exit_door.line = Line(Point(0.0f, 3.0f), Point(0.0f, 5.0f));
    floor->add_door(std::move(exit_door));
    building.add_exit_door(2);

    SECTION("building statistics") {
        REQUIRE(building.name() == "Simple Office");
        REQUIRE(building.floor_count() == 1);
        REQUIRE(building.room_count() == 2);
        REQUIRE(building.door_count() == 2);
        REQUIRE(building.exit_door_count() == 1);
        REQUIRE(building.total_occupancy() == 55);
    }

    SECTION("area calculations") {
        // Room 1: 10 * 8 = 80 m2
        // Room 2: 5 * 4 = 20 m2
        // Total: 100 m2
        REQUIRE(building.total_area() == Catch::Approx(100.0f));
    }

    SECTION("room access") {
        Room* r1 = building.room(1);
        REQUIRE(r1 != nullptr);
        REQUIRE(r1->name == "Office");
        REQUIRE(r1->capacity == 50);
        REQUIRE(r1->area() == Catch::Approx(80.0f));

        Room* r2 = building.room(2);
        REQUIRE(r2 != nullptr);
        REQUIRE(r2->name == "Storage");
        REQUIRE(r2->capacity == 5);
        REQUIRE(r2->area() == Catch::Approx(20.0f));
    }

    SECTION("door access") {
        Door* d1 = building.door(1);
        REQUIRE(d1 != nullptr);
        REQUIRE(d1->room_a == 1);
        REQUIRE(d1->room_b == 2);
        REQUIRE(!d1->is_exit);

        Door* d2 = building.door(2);
        REQUIRE(d2 != nullptr);
        REQUIRE(d2->is_exit);
        // Effective width = 2.0 - 2*0.15 = 1.7
        REQUIRE(d2->effective_width() == Catch::Approx(1.7f));
    }

    SECTION("reachability") {
        REQUIRE(building.all_rooms_can_exit());
        auto path = building.path_to_exit(1);
        REQUIRE(!path.empty());
    }

    SECTION("validation") {
        schema::ValidationErrors errors;
        bool valid = schema::validate_building(building, errors);
        REQUIRE(valid);
        REQUIRE(errors.empty());
    }
}

TEST_CASE("Geometry: polygon operations", "[integration][geometry]") {
    // Square: 10m x 10m
    Polygon square({
        Vec2(0.0f, 0.0f),
        Vec2(10.0f, 0.0f),
        Vec2(10.0f, 10.0f),
        Vec2(0.0f, 10.0f)
    });

    SECTION("area") {
        REQUIRE(square.area() == Catch::Approx(100.0f));
    }

    SECTION("perimeter") {
        REQUIRE(square.perimeter() == Catch::Approx(40.0f));
    }

    SECTION("centroid") {
        Vec2 c = square.centroid();
        REQUIRE(c.x == Catch::Approx(5.0f));
        REQUIRE(c.y == Catch::Approx(5.0f));
    }

    SECTION("point containment") {
        Point inside(5.0f, 5.0f);
        Point outside(15.0f, 15.0f);
        Point on_edge(5.0f, 0.0f);

        REQUIRE(square.contains(inside));
        REQUIRE(!square.contains(outside));
        REQUIRE(square.on_boundary(on_edge));
    }
}

TEST_CASE("Geometry: line intersection", "[integration][geometry]") {
    Line horizontal(Point(0.0f, 5.0f), Point(10.0f, 5.0f));
    Line vertical(Point(5.0f, 0.0f), Point(5.0f, 10.0f));

    auto intersection = horizontal.segment_intersection(vertical);

    REQUIRE(intersection.has_value());
    REQUIRE(intersection->x() == Catch::Approx(5.0f));
    REQUIRE(intersection->y() == Catch::Approx(5.0f));
}

TEST_CASE("Schema: validation constants", "[integration][schema]") {
    using namespace schema;

    SECTION("floor height limits") {
        ValidationErrors errors;

        // Valid height
        REQUIRE(validate_height(3.0f, errors));
        REQUIRE(errors.empty());

        // Invalid height (too low)
        errors.clear();
        REQUIRE(!validate_height(0.5f, errors));

        // Invalid height (too high)
        errors.clear();
        REQUIRE(!validate_height(15.0f, errors));
    }

    SECTION("door width limits") {
        ValidationErrors errors;

        // Valid width
        REQUIRE(validate_door_width(0.9f, errors));
        REQUIRE(errors.empty());

        // Invalid width (too narrow)
        errors.clear();
        REQUIRE(!validate_door_width(0.3f, errors));

        // Invalid width (too wide)
        errors.clear();
        REQUIRE(!validate_door_width(6.0f, errors));
    }

    SECTION("room capacity limits") {
        ValidationErrors errors;

        // Valid capacity
        REQUIRE(validate_capacity(100, errors));
        REQUIRE(errors.empty());

        // Invalid capacity (too high)
        errors.clear();
        REQUIRE(!validate_capacity(200000, errors));
    }
}

TEST_CASE("Building: validation errors", "[integration][building]") {
    Building building;
    building.set_name("Invalid Building");
    building.add_floor(0, 3.0f);

    // Add room with no exit
    Floor* floor = building.floor(0);
    Room room;
    room.id = 1;
    room.geometry = Polygon({
        Vec2(0.0f, 0.0f),
        Vec2(5.0f, 0.0f),
        Vec2(5.0f, 5.0f),
        Vec2(0.0f, 5.0f)
    });
    room.capacity = 10;
    floor->add_room(std::move(room));

    SECTION("missing exit is invalid") {
        schema::ValidationErrors errors;
        bool valid = schema::validate_building(building, errors);

        REQUIRE(!valid);
        REQUIRE(!errors.empty());

        // Should have "missing exit" error
        bool has_exit_error = false;
        for (const auto& err : errors) {
            if (err.message.find("exit") != std::string::npos) {
                has_exit_error = true;
                break;
            }
        }
        REQUIRE(has_exit_error);
    }
}
