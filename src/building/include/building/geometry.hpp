// =============================================================================
// EVAC-SIM: Geometry Primitives
// =============================================================================
//
// This file provides 2D geometry primitives for the building model:
//   - Point: Vec2 wrapper with distance functions
//   - Line: Line segment with intersection tests
//   - Polygon: Room geometry with area/perimeter
//   - Circle: For agent collision detection
//
// All geometry uses SI units (meters).
//
// FR-24: No hardcoded physics constants - all from params.hpp
//
// =============================================================================

#pragma once

#include <evac-sim/types.hpp>
#include <evac-sim/errors.hpp>
#include <algorithm>
#include <cmath>
#include <vector>

namespace evacsim {
namespace geometry {

// =============================================================================
// Constants (from Weidmann params)
// =============================================================================

// Boundary layer width (meters) - clearance from walls
// Source: SFPE Handbook 5th Ed. Table 4-2 [P1]
constexpr float32 BOUNDARY_LAYER_WIDTH = 0.15f;  // [P1]

// Minimum polygon area (m²) - reject degenerate rooms
constexpr float32 MIN_POLYGON_AREA = 0.01f;  // 10cm x 10cm

// Epsilon for floating-point comparisons
constexpr float32 EPSILON = 1e-6f;

// =============================================================================
// Point - Vec2 wrapper with distance functions
// =============================================================================

struct Point {
    Vec2 pos;

    Point() : pos(0.0f, 0.0f) {}
    Point(float32 x, float32 y) : pos(x, y) {}
    explicit Point(const Vec2& v) : pos(v) {}

    float32 x() const { return pos.x; }
    float32 y() const { return pos.y; }

    float32 distance_to(const Point& other) const {
        return (pos - other.pos).length();
    }

    float32 distance_squared_to(const Point& other) const {
        return (pos - other.pos).length_squared();
    }

    Point operator+(const Vec2& v) const { return Point(pos + v); }
    Point operator-(const Vec2& v) const { return Point(pos - v); }
    Point& operator+=(const Vec2& v) { pos += v; return *this; }

    bool operator==(const Point& other) const { return pos == other.pos; }
    bool operator!=(const Point& other) const { return pos != other.pos; }
};

// =============================================================================
// Line - Line segment with intersection tests
// =============================================================================

struct Line {
    Point a;
    Point b;

    Line() {}
    Line(const Point& a, const Point& b) : a(a), b(b) {}
    Line(const Vec2& a, const Vec2& b) : a(a), b(b) {}

    Vec2 to_vec() const { return b.pos - a.pos; }
    float32 length() const { return (b.pos - a.pos).length(); }
    float32 length_squared() const { return (b.pos - a.pos).length_squared(); }

    Vec2 direction() const { return to_vec().normalized(); }
    Vec2 normal() const { return Vec2(-direction().y, direction().x); }

    // Signed distance from point to line (positive = left of direction)
    float32 signed_distance(const Point& p) const {
        Vec2 ap = p.pos - a.pos;
        return ap.cross(direction());
    }

    // Closest point on line segment to given point
    Point closest_point(const Point& p) const {
        Vec2 ab = b.pos - a.pos;
        float32 t = std::clamp((p.pos - a.pos).dot(ab) / ab.length_squared(), 0.0f, 1.0f);
        return Point(a.pos + ab * t);
    }

    // Distance from point to line segment
    float32 distance_to(const Point& p) const {
        return p.distance_to(closest_point(p));
    }

    // Check if point is on line segment (within epsilon)
    bool contains(const Point& p) const {
        float32 dist = distance_to(p);
        return dist < EPSILON;
    }

    // Check if two line segments intersect
    bool intersects(const Line& other) const {
        return segment_intersection(other).has_value();
    }

    // Get intersection point with another line segment
    // Returns nullopt if no intersection
    std::optional<Point> segment_intersection(const Line& other) const {
        Vec2 p = a.pos;
        Vec2 r = to_vec();
        Vec2 q = other.a.pos;
        Vec2 s = other.to_vec();

        float32 rxs = r.cross(s);
        float32 qmp = (q - p).cross(r);

        // Parallel lines
        if (std::abs(rxs) < EPSILON) {
            return std::nullopt;
        }

        float32 t = (q - p).cross(s) / rxs;
        float32 u = qmp / rxs;

        // Check if intersection is within both segments
        if (t >= 0.0f && t <= 1.0f && u >= 0.0f && u <= 1.0f) {
            return Point(p + r * t);
        }

        return std::nullopt;
    }
};

// =============================================================================
// Polygon - Room geometry
// =============================================================================

class Polygon {
public:
    using Vertex = Point;
    using Vertices = std::vector<Vertex>;

private:
    Vertices vertices_;

public:
    Polygon() = default;

    // Construct from vertex list (assumed to be in order, no validation)
    explicit Polygon(Vertices vertices) : vertices_(std::move(vertices)) {}

    // Construct from Vec2 list
    explicit Polygon(const std::vector<Vec2>& points) {
        vertices_.reserve(points.size());
        for (const auto& p : points) {
            vertices_.push_back(Point(p));
        }
    }

    // Construct from raw float array (x0, y0, x1, y1, ...)
    explicit Polygon(const float32* coords, size_t count) {
        EVACSIM_ASSERT(count % 2 == 0, "Coordinate count must be even");
        vertices_.reserve(count / 2);
        for (size_t i = 0; i < count; i += 2) {
            vertices_.push_back(Point(coords[i], coords[i + 1]));
        }
    }

    // Accessors
    const Vertices& vertices() const { return vertices_; }
    size_t vertex_count() const { return vertices_.size(); }
    bool empty() const { return vertices_.empty(); }

    const Vertex& vertex(size_t i) const {
        EVACSIM_ASSERT(i < vertex_count(), "Vertex index out of bounds");
        return vertices_[i];
    }

    Vertex& vertex(size_t i) {
        EVACSIM_ASSERT(i < vertex_count(), "Vertex index out of bounds");
        return vertices_[i];
    }

    // Get edge as Line
    Line edge(size_t i) const {
        size_t n = vertex_count();
        return Line(vertices_[i], vertices_[(i + 1) % n]);
    }

    // Get all edges
    std::vector<Line> edges() const {
        std::vector<Line> result;
        size_t n = vertex_count();
        result.reserve(n);
        for (size_t i = 0; i < n; ++i) {
            result.push_back(edge(i));
        }
        return result;
    }

    // =======================================================================
    // Area and Perimeter
    // =======================================================================

    // Calculate signed area using shoelace formula
    // Positive = counter-clockwise, Negative = clockwise
    float32 signed_area() const {
        size_t n = vertex_count();
        if (n < 3) return 0.0f;

        float32 sum = 0.0f;
        for (size_t i = 0; i < n; ++i) {
            size_t j = (i + 1) % n;
            sum += vertices_[i].x() * vertices_[j].y();
            sum -= vertices_[j].x() * vertices_[i].y();
        }
        return sum * 0.5f;
    }

    // Absolute area
    float32 area() const { return std::abs(signed_area()); }

    // Perimeter (total edge length)
    float32 perimeter() const {
        size_t n = vertex_count();
        if (n < 2) return 0.0f;

        float32 sum = 0.0f;
        for (size_t i = 0; i < n; ++i) {
            sum += edge(i).length();
        }
        return sum;
    }

    // Centroid (center of mass)
    Vec2 centroid() const {
        size_t n = vertex_count();
        if (n == 0) return Vec2(0.0f, 0.0f);
        if (n == 1) return vertices_[0].pos;
        if (n == 2) return (vertices_[0].pos + vertices_[1].pos) * 0.5f;

        float32 a = signed_area();
        if (std::abs(a) < EPSILON) {
            // Degenerate polygon, return average of vertices
            Vec2 sum(0.0f, 0.0f);
            for (const auto& v : vertices_) {
                sum += v.pos;
            }
            return sum / static_cast<float32>(n);
        }

        float32 factor = 1.0f / (6.0f * a);
        float32 cx = 0.0f;
        float32 cy = 0.0f;

        for (size_t i = 0; i < n; ++i) {
            size_t j = (i + 1) % n;
            float32 cross = vertices_[i].x() * vertices_[j].y() -
                           vertices_[j].x() * vertices_[i].y();
            cx += (vertices_[i].x() + vertices_[j].x()) * cross;
            cy += (vertices_[i].y() + vertices_[j].y()) * cross;
        }

        return Vec2(cx * factor, cy * factor);
    }

    // =======================================================================
    // Validation
    // =======================================================================

    // Check if polygon is valid (at least 3 vertices, non-zero area)
    bool is_valid() const {
        return vertex_count() >= 3 && area() > MIN_POLYGON_AREA;
    }

    // Check if vertices are in counter-clockwise order
    bool is_counter_clockwise() const {
        return signed_area() > 0.0f;
    }

    // Ensure counter-clockwise orientation
    void ensure_counter_clockwise() {
        if (!is_counter_clockwise()) {
            std::reverse(vertices_.begin() + 1, vertices_.end());
        }
    }

    // =======================================================================
    // Point inclusion (ray casting)
    // =======================================================================

    // Check if point is inside polygon using ray casting algorithm
    bool contains(const Point& p) const {
        size_t n = vertex_count();
        if (n < 3) return false;

        bool inside = false;
        for (size_t i = 0, j = n - 1; i < n; j = i++) {
            const Vec2& vi = vertices_[i].pos;
            const Vec2& vj = vertices_[j].pos;

            if (((vi.y > p.y()) != (vj.y > p.y())) &&
                (p.x() < (vj.x - vi.x) * (p.y() - vi.y) / (vj.y - vi.y) + vi.x)) {
                inside = !inside;
            }
        }
        return inside;
    }

    // Check if point is on polygon boundary
    bool on_boundary(const Point& p) const {
        size_t n = vertex_count();
        for (size_t i = 0; i < n; ++i) {
            if (edge(i).contains(p)) {
                return true;
            }
        }
        return false;
    }

    // =======================================================================
    // Intersection tests
    // =======================================================================

    // Check if polygon contains another polygon
    bool contains(const Polygon& other) const {
        for (const auto& v : other.vertices()) {
            if (!contains(v)) {
                return false;
            }
        }
        return true;
    }

    // Check if two polygons overlap
    bool overlaps(const Polygon& other) const {
        // Check if any vertex of other is inside this
        for (const auto& v : other.vertices()) {
            if (contains(v)) {
                return true;
            }
        }

        // Check if any vertex of this is inside other
        for (const auto& v : vertices_) {
            if (other.contains(v)) {
                return true;
            }
        }

        // Check if any edges intersect
        for (const auto& e1 : edges()) {
            for (const auto& e2 : other.edges()) {
                if (e1.intersects(e2)) {
                    return true;
                }
            }
        }

        return false;
    }

    // Check if polygon intersects with line
    bool intersects(const Line& line) const {
        // If either endpoint is inside, they intersect
        if (contains(line.a) || contains(line.b)) {
            return true;
        }

        // Check if line intersects any edge
        for (const auto& edge : edges()) {
            if (line.intersects(edge)) {
                return true;
            }
        }

        return false;
    }
};

// =============================================================================
// Circle - For agent collision detection
// =============================================================================

struct Circle {
    Point center;
    float32 radius;

    Circle() : center(), radius(0.0f) {}
    Circle(const Point& center, float32 radius) : center(center), radius(radius) {}
    Circle(const Vec2& center, float32 radius) : center(center), radius(radius) {}

    float32 diameter() const { return 2.0f * radius; }
    float32 area() const { return 3.14159265358979f * radius * radius; }

    bool contains(const Point& p) const {
        return center.distance_squared_to(p) <= radius * radius;
    }

    bool contains(const Vec2& p) const {
        return center.distance_squared_to(Point(p)) <= radius * radius;
    }

    bool intersects(const Line& line) const {
        return line.distance_to(center) <= radius;
    }

    bool intersects(const Circle& other) const {
        float32 dist = center.distance_to(other.center);
        return dist <= radius + other.radius;
    }

    // Get closest point on circle boundary to point
    Point closest_point(const Point& p) const {
        Vec2 dir = (p.pos - center.pos).normalized();
        return Point(center.pos + dir * radius);
    }
};

// =============================================================================
// Utility functions
// =============================================================================

// Check if two polygons are equal (same vertices, same order)
bool polygons_equal(const Polygon& a, const Polygon& b);

// Compute Minkowski sum of polygon and circle (for agent collision)
// Returns expanded polygon with rounded corners

// Compute convex hull of point set (Graham scan)
Polygon convex_hull(const std::vector<Point>& points);

// Compute bounding box of polygon
struct BoundingBox {
    Vec2 min_pt;
    Vec2 max_pt;

    BoundingBox() : min_pt(0, 0), max_pt(0, 0) {}
    BoundingBox(const Vec2& min_pt, const Vec2& max_pt) : min_pt(min_pt), max_pt(max_pt) {}

    float32 width() const { return max_pt.x - min_pt.x; }
    float32 height() const { return max_pt.y - min_pt.y; }
    Vec2 center() const { return (min_pt + max_pt) * 0.5f; }

    bool contains(const Point& p) const {
        return p.x() >= min_pt.x && p.x() <= max_pt.x &&
               p.y() >= min_pt.y && p.y() <= max_pt.y;
    }

    bool contains(const Vec2& p) const {
        return p.x >= min_pt.x && p.x <= max_pt.x &&
               p.y >= min_pt.y && p.y <= max_pt.y;
    }

    bool intersects(const BoundingBox& other) const {
        return !(max_pt.x < other.min_pt.x || min_pt.x > other.max_pt.x ||
                 max_pt.y < other.min_pt.y || min_pt.y > other.max_pt.y);
    }

    static BoundingBox from_polygon(const Polygon& poly);
    static BoundingBox from_points(const std::vector<Point>& points);
};

BoundingBox BoundingBox::from_polygon(const Polygon& poly) {
    if (poly.empty()) return BoundingBox();

    const auto& verts = poly.vertices();
    Vec2 min_pt = verts[0].pos;
    Vec2 max_pt = verts[0].pos;

    for (const auto& v : verts) {
        min_pt.x = std::min(min_pt.x, v.x());
        min_pt.y = std::min(min_pt.y, v.y());
        max_pt.x = std::max(max_pt.x, v.x());
        max_pt.y = std::max(max_pt.y, v.y());
    }

    return BoundingBox(min_pt, max_pt);
}

BoundingBox BoundingBox::from_points(const std::vector<Point>& points) {
    if (points.empty()) return BoundingBox();

    Vec2 min_pt = points[0].pos;
    Vec2 max_pt = points[0].pos;

    for (const auto& p : points) {
        min_pt.x = std::min(min_pt.x, p.x());
        min_pt.y = std::min(min_pt.y, p.y());
        max_pt.x = std::max(max_pt.x, p.x());
        max_pt.y = std::max(max_pt.y, p.y());
    }

    return BoundingBox(min_pt, max_pt);
}

}  // namespace geometry
}  // namespace evacsim
