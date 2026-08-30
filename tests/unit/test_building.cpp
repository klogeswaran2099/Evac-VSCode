// =============================================================================
// EVAC-SIM: Building Model Tests
// =============================================================================

#include <catch2/catch_test_macros.hpp>
#include <building/geometry.hpp>
#include <building/floor.hpp>
#include <building/building.hpp>

using namespace evacsim;
using namespace evacsim::geometry;

TEST_CASE("Geometry: Point operations") {
    Point p1(0.0f, 0.0f);
    Point p2(3.0f, 4.0f);

    SECTION("Distance calculation") {
        float32 dist = p1.distance_to(p2);
        REQUIRE(dist == Catch::Approx(5.0f));
    }

    SECTION("Distance squared") {
        float32 dist2 = p1.distance_squared_to(p2);
        REQUIRE(dist2 == Catch::Approx(25.0f));
    }
}

TEST_CASE("Geometry: Line operations") {
    Line line(Point(0.0f, 0.0f), Point(4.0f, 0.0f));

    SECTION("Length") {
        REQUIRE(line.length() == Catch::Approx(4.0f));
    }

    SECTION("Direction") {
        Vec2 dir = line.direction();
        REQUIRE(dir.x == Catch::Approx(1.0f));
        REQUIRE(dir.y == Catch::Approx(0.0f));
    }

    SECTION("Normal") {
        Vec2 normal = line.normal();
        REQUIRE(normal.x == Catch::Approx(0.0f));
        REQUIRE(normal.y == Catch::Approx(1.0f));
    }

    SECTION("Closest point") {
        Point p(2.0f, 3.0f);
        Point closest = line.closest_point(p);
        REQUIRE(closest.x() == Catch::Approx(2.0f));
        REQUIRE(closest.y() == Catch::Approx(0.0f));
    }
}

TEST_CASE("Geometry: Line intersection") {
    SECTION("Perpendicular intersection") {
        Line line1(Point(0.0f, 0.0f), Point(4.0f, 0.0f));
        Line line2(Point(2.0f, -2.0f), Point(2.0f, 2.0f));

        auto intersection = line1.segment_intersection(line2);
        REQUIRE(intersection.has_value());
        REQUIRE(intersection->x() == Catch::Approx(2.0f));
        REQUIRE(intersection->y() == Catch::Approx(0.0f));
    }

    SECTION("No intersection - parallel") {
        Line line1(Point(0.0f, 0.0f), Point(4.0f, 0.0f));
        Line line2(Point(0.0f, 2.0f), Point(4.0f, 2.0f));

        auto intersection = line1.segment_intersection(line2);
        REQUIRE(!intersection.has_value());
    }

    SECTION("No intersection - disjoint") {
        Line line1(Point(0.0f, 0.0f), Point(1.0f, 1.0f));
        Line line2(Point(2.0f, 2.0f), Point(3.0f, 3.0f));

        auto intersection = line1.segment_intersection(line2);
        REQUIRE(!intersection.has_value());
    }
}

TEST_CASE("Geometry: Polygon operations") {
    // Create a square (counter-clockwise)
    std::vector<Vec2> vertices = {
        Vec2(0.0f, 0.0f),
        Vec2(4.0f, 0.0f),
        Vec2(4.0f, 3.0f),
        Vec2(0.0f, 3.0f)
    };
    Polygon square(vertices);

    SECTION("Area") {
        REQUIRE(square.area() == Catch::Approx(12.0f));
    }

    SECTION("Perimeter") {
        REQUIRE(square.perimeter() == Catch::Approx(14.0f));
    }

    SECTION("Centroid") {
        Vec2 c = square.centroid();
        REQUIRE(c.x == Catch::Approx(2.0f));
        REQUIRE(c.y == Catch::Approx(1.5f));
    }

    SECTION("Point containment - inside") {
        Point p(2.0f, 1.5f);
        REQUIRE(square.contains(p));
    }

    SECTION("Point containment - outside") {
        Point p(5.0f, 1.5f);
        REQUIRE(!square.contains(p));
    }

    SECTION("Point on boundary") {
        Point p(2.0f, 0.0f);
        REQUIRE(square.on_boundary(p));
    }

    SECTION("Counter-clockwise orientation") {
        REQUIRE(square.is_counter_clockwise());
    }
}

TEST_CASE("Geometry: Triangle") {
    // Create a right triangle
    std::vector<Vec2> vertices = {
        Vec2(0.0f, 0.0f),
        Vec2(3.0f, 0.0f),
        Vec2(0.0f, 4.0f)
    };
    Polygon triangle(vertices);

    SECTION("Area (right triangle = 0.5 * base * height)") {
        REQUIRE(triangle.area() == Catch::Approx(6.0f));
    }

    SECTION("Perimeter") {
        REQUIRE(triangle.perimeter() == Catch::Approx(12.0f));  // 3 + 4 + 5
    }
}

TEST_CASE("Geometry: Bounding box") {
    std::vector<Point> points = {
        Point(1.0f, 2.0f),
        Point(5.0f, 3.0f),
        Point(-1.0f, 7.0f),
        Point(3.0f, -2.0f)
    };

    BoundingBox bbox = BoundingBox::from_points(points);

    REQUIRE(bbox.min_pt.x == Catch::Approx(-1.0f));
    REQUIRE(bbox.min_pt.y == Catch::Approx(-2.0f));
    REQUIRE(bbox.max_pt.x == Catch::Approx(5.0f));
    REQUIRE(bbox.max_pt.y == Catch::Approx(7.0f));

    SECTION("Contains point") {
        REQUIRE(bbox.contains(Point(2.0f, 3.0f)));
        REQUIRE(!bbox.contains(Point(10.0f, 3.0f)));
    }
}

TEST_CASE("Geometry: Circle operations") {
    Circle circle(Point(0.0f, 0.0f), 2.0f);

    SECTION("Area") {
        float32 expected_area = 3.14159f * 4.0f;
        REQUIRE(circle.area() == Catch::Approx(expected_area).margin(0.01f));
    }

    SECTION("Point containment - inside") {
        REQUIRE(circle.contains(Point(1.0f, 1.0f)));
    }

    SECTION("Point containment - outside") {
        REQUIRE(!circle.contains(Point(3.0f, 0.0f)));
    }

    SECTION("Point containment - on boundary") {
        REQUIRE(circle.contains(Point(2.0f, 0.0f)));
    }
}

TEST_CASE("Floor: Basic operations") {
    Floor floor;
    floor.set_level(0);
    floor.set_height(3.0f);

    SECTION("Level and height") {
        REQUIRE(floor.level() == 0);
        REQUIRE(floor.height() == Catch::Approx(3.0f));
    }

    SECTION("Empty floor") {
        REQUIRE(floor.room_count() == 0);
        REQUIRE(floor.door_count() == 0);
    }
}

TEST_CASE("Floor: Room management") {
    Floor floor;
    floor.set_level(0);

    SECTION("Add room") {
        Room room;
        room.id = 1;
        room.name = "Office";
        room.capacity = 10;
        room.geometry = Polygon({
            Vec2(0.0f, 0.0f),
            Vec2(4.0f, 0.0f),
            Vec2(4.0f, 3.0f),
            Vec2(0.0f, 3.0f)
        });

        Room* added = floor.add_room(std::move(room));
        REQUIRE(added != nullptr);
        REQUIRE(floor.room_count() == 1);

        Room* found = floor.find_room(1);
        REQUIRE(found != nullptr);
        REQUIRE(found->name == "Office");
        REQUIRE(found->capacity == 10);
    }
}

TEST_CASE("Floor: Door management") {
    Floor floor;
    floor.set_level(0);

    SECTION("Add door") {
        Door door;
        door.id = 1;
        door.name = "Main Door";
        door.width = 0.9f;
        door.line = Line(Point(0.0f, 0.0f), Point(0.9f, 0.0f));
        door.is_exit = true;

        Door* added = floor.add_door(std::move(door));
        REQUIRE(added != nullptr);
        REQUIRE(floor.door_count() == 1);

        Door* found = floor.find_door(1);
        REQUIRE(found != nullptr);
        REQUIRE(found->is_exit);
        REQUIRE(found->effective_width() == Catch::Approx(0.6f));  // 0.9 - 2*0.15
    }
}

TEST_CASE("Building: Basic operations") {
    Building building;
    building.set_name("Test Building");

    REQUIRE(building.name() == "Test Building");
    REQUIRE(building.floor_count() == 0);
    REQUIRE(building.room_count() == 0);
    REQUIRE(building.door_count() == 0);
}

TEST_CASE("Building: Floor management") {
    Building building;

    SECTION("Add floor") {
        Floor* floor = building.add_floor(0, 3.0f);
        REQUIRE(floor != nullptr);
        REQUIRE(building.floor_count() == 1);
        REQUIRE(building.has_floor(0));

        Floor* found = building.floor(0);
        REQUIRE(found != nullptr);
        REQUIRE(found->level() == 0);
        REQUIRE(found->height() == Catch::Approx(3.0f));
    }

    SECTION("Add multiple floors") {
        building.add_floor(0, 3.0f);
        building.add_floor(1, 3.0f);
        building.add_floor(2, 3.0f);

        REQUIRE(building.floor_count() == 3);
        REQUIRE(building.min_level() == 0);
        REQUIRE(building.max_level() == 2);
    }
}

TEST_CASE("Building: Room management") {
    Building building;
    building.add_floor(0);

    Floor* floor = building.floor(0);

    Room room;
    room.id = 1;
    room.name = "Office";
    room.capacity = 20;
    room.geometry = Polygon({
        Vec2(0.0f, 0.0f),
        Vec2(10.0f, 0.0f),
        Vec2(10.0f, 5.0f),
        Vec2(0.0f, 5.0f)
    });
    floor->add_room(std::move(room));

    SECTION("Find room by ID") {
        Room* found = building.room(1);
        REQUIRE(found != nullptr);
        REQUIRE(found->name == "Office");
        REQUIRE(found->capacity == 20);
    }

    SECTION("Room area calculation") {
        Room* found = building.room(1);
        REQUIRE(found->area() == Catch::Approx(50.0f));
    }

    SECTION("All rooms") {
        auto all_rooms = building.all_rooms();
        REQUIRE(all_rooms.size() == 1);
    }
}

TEST_CASE("Building: Door management") {
    Building building;
    building.add_floor(0);

    Floor* floor = building.floor(0);

    Door door;
    door.id = 1;
    door.name = "Exit Door";
    door.room_a = 1;
    door.width = 0.9f;
    door.line = Line(Point(5.0f, 0.0f), Point(5.9f, 0.0f));
    door.is_exit = true;
    floor->add_door(std::move(door));

    building.add_exit_door(1);

    SECTION("Find door by ID") {
        Door* found = building.door(1);
        REQUIRE(found != nullptr);
        REQUIRE(found->is_exit);
    }

    SECTION("Exit doors") {
        REQUIRE(building.exit_door_count() == 1);
        Door* exit = building.exit_door(1);
        REQUIRE(exit != nullptr);
    }
}

TEST_CASE("Building: Simple office floor") {
    Building building;
    building.set_name("Simple Office");
    building.add_floor(0);

    Floor* floor = building.floor(0);

    // Create two rooms connected by a door
    Room room1;
    room1.id = 1;
    room1.name = "Room 1";
    room1.capacity = 10;
    room1.geometry = Polygon({
        Vec2(0.0f, 0.0f),
        Vec2(5.0f, 0.0f),
        Vec2(5.0f, 4.0f),
        Vec2(0.0f, 4.0f)
    });

    Room room2;
    room2.id = 2;
    room2.name = "Room 2";
    room2.capacity = 15;
    room2.geometry = Polygon({
        Vec2(5.0f, 0.0f),
        Vec2(10.0f, 0.0f),
        Vec2(10.0f, 4.0f),
        Vec2(5.0f, 4.0f)
    });

    floor->add_room(std::move(room1));
    floor->add_room(std::move(room2));

    // Create connecting door
    Door door;
    door.id = 1;
    door.name = "Door between rooms";
    door.room_a = 1;
    door.room_b = 2;
    door.width = 1.0f;
    door.line = Line(Point(5.0f, 1.5f), Point(5.0f, 2.5f));
    floor->add_door(std::move(door));

    SECTION("Building statistics") {
        REQUIRE(building.room_count() == 2);
        REQUIRE(building.total_occupancy() == 25);
        REQUIRE(building.total_area() == Catch::Approx(40.0f));  // 5*4 + 5*4
    }

    SECTION("Reachability - connected rooms") {
        REQUIRE(building.are_rooms_connected(1, 2));
        REQUIRE(building.are_rooms_connected(2, 1));
    }
}

TEST_CASE("Building: Building with exit") {
    Building building;
    building.set_name("Office with Exit");
    building.add_floor(0);

    Floor* floor = building.floor(0);

    // Room with exit door
    Room room;
    room.id = 1;
    room.name = "Main Room";
    room.capacity = 50;
    room.geometry = Polygon({
        Vec2(0.0f, 0.0f),
        Vec2(10.0f, 0.0f),
        Vec2(10.0f, 8.0f),
        Vec2(0.0f, 8.0f)
    });
    room.door_ids.push_back(1);  // Door to exit
    floor->add_room(std::move(room));

    // Exit door
    Door exit_door;
    exit_door.id = 1;
    exit_door.name = "Main Exit";
    exit_door.room_a = 1;
    exit_door.width = 2.0f;
    exit_door.line = Line(Point(10.0f, 3.0f), Point(10.0f, 5.0f));
    exit_door.is_exit = true;
    floor->add_door(std::move(exit_door));
    building.add_exit_door(1);

    SECTION("Exit door") {
        REQUIRE(building.exit_door_count() == 1);
        Door* exit = building.exit_door(1);
        REQUIRE(exit != nullptr);
        REQUIRE(exit->is_exit);
    }

    SECTION("Room can exit") {
        auto path = building.path_to_exit(1);
        // Path should include the room and the exit
        REQUIRE(!path.empty());
    }
}

TEST_CASE("Building: Validation") {
    Building building;

    SECTION("Empty building is invalid") {
        REQUIRE(!building.is_valid());
    }

    SECTION("Building with floor but no exits is invalid") {
        building.add_floor(0);
        Floor* floor = building.floor(0);

        Room room;
        room.id = 1;
        room.geometry = Polygon({
            Vec2(0.0f, 0.0f),
            Vec2(5.0f, 0.0f),
            Vec2(5.0f, 5.0f),
            Vec2(0.0f, 5.0f)
        });
        floor->add_room(std::move(room));

        REQUIRE(!building.is_valid());  // No exit
    }
}
