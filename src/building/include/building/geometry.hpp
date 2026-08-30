// =============================================================================
// EVAC-SIM: Geometry Module
// =============================================================================

#pragma once

#include "core/types.hpp"
#include <vector>
#include <cmath>
#include <optional>

namespace evacsim {
namespace geometry {

// =============================================================================
// Point
// =============================================================================

class Point {
public:
    Point() : x(0.0f), y(0.0f) {}
    Point(float x, float y) : x(x), y(y) {}
    Point(Vec2 v) : x(v.x), y(v.y) {}
    
    float distance_to(const Point& other) const {
        float dx = x - other.x;
        float dy = y - other.y;
        return std::sqrt(dx*dx + dy*dy);
    }
    
    float distance_squared_to(const Point& other) const {
        float dx = x - other.x;
        float dy = y - other.y;
        return dx*dx + dy*dy;
    }
    
    Vec2 to_vec2() const { return Vec2(x, y); }
    
    float x, y;
};

// =============================================================================
// Line
// =============================================================================

class Line {
public:
    Line() : a_(0, 0), b_(1, 0) {}
    Line(Point a, Point b) : a_(a), b_(b) {}
    
    float length() const {
        return a_.distance_to(b_);
    }
    
    Vec2 direction() const {
        float len = length();
        if (len < 1e-6f) return Vec2(0, 0);
        return Vec2((b_.x - a_.x) / len, (b_.y - a_.y) / len);
    }
    
    Vec2 normal() const {
        Vec2 dir = direction();
        return Vec2(-dir.y, dir.x);
    }
    
    Point closest_point(const Point& p) const {
        Vec2 ap(p.x - a_.x, p.y - a_.y);
        Vec2 ab(b_.x - a_.x, b_.y - a_.y);
        float t = (ap.x * ab.x + ap.y * ab.y) / (ab.x * ab.x + ab.y * ab.y);
        t = std::max(0.0f, std::min(1.0f, t));
        return Point(a_.x + t * ab.x, a_.y + t * ab.y);
    }
    
    std::optional<Point> segment_intersection(const Line& other) const {
        float x1 = a_.x, y1 = a_.y;
        float x2 = b_.x, y2 = b_.y;
        float x3 = other.a_.x, y3 = other.a_.y;
        float x4 = other.b_.x, y4 = other.b_.y;
        
        float denom = (x1 - x2) * (y3 - y4) - (y1 - y2) * (x3 - x4);
        if (std::abs(denom) < 1e-6f) return std::nullopt;
        
        float t = ((x1 - x3) * (y3 - y4) - (y1 - y3) * (x3 - x4)) / denom;
        float u = -((x1 - x2) * (y1 - y3) - (y1 - y2) * (x1 - x3)) / denom;
        
        if (t >= 0 && t <= 1 && u >= 0 && u <= 1) {
            return Point(x1 + t * (x2 - x1), y1 + t * (y2 - y1));
        }
        return std::nullopt;
    }

private:
    Point a_, b_;
};

// =============================================================================
// Polygon
// =============================================================================

class Polygon {
public:
    Polygon() {}
    Polygon(std::vector<Vec2> vertices) : vertices_(vertices) {}
    
    float area() const {
        if (vertices_.size() < 3) return 0.0f;
        float a = 0;
        for (size_t i = 0; i < vertices_.size(); ++i) {
            size_t j = (i + 1) % vertices_.size();
            a += vertices_[i].x * vertices_[j].y;
            a -= vertices_[j].x * vertices_[i].y;
        }
        return std::abs(a) * 0.5f;
    }
    
    float perimeter() const {
        float p = 0;
        for (size_t i = 0; i < vertices_.size(); ++i) {
            size_t j = (i + 1) % vertices_.size();
            Vec2 diff = vertices_[j] - vertices_[i];
            p += diff.length();
        }
        return p;
    }
    
    Vec2 centroid() const {
        float cx = 0, cy = 0;
        for (const auto& v : vertices_) {
            cx += v.x;
            cy += v.y;
        }
        if (vertices_.empty()) return Vec2(0, 0);
        return Vec2(cx / vertices_.size(), cy / vertices_.size());
    }
    
    bool contains(Point p) const {
        if (vertices_.empty()) return false;
        bool inside = false;
        size_t n = vertices_.size();
        for (size_t i = 0, j = n - 1; i < n; j = i++) {
            if (((vertices_[i].y > p.y) != (vertices_[j].y > p.y) &&
                (p.x < (vertices_[j].x - vertices_[i].x) * (p.y - vertices_[i].y) / (vertices_[j].y - vertices_[i].y) + vertices_[i].x)) {
                inside = !inside;
            }
        }
        return inside;
    }
    
    bool on_boundary(Point p) const {
        for (size_t i = 0; i < vertices_.size(); ++i) {
            size_t j = (i + 1) % vertices_.size();
            Line edge(vertices_[i], vertices_[j]);
            if (edge.closest_point(p).distance_to(p) < 1e-6f) return true;
        }
        return false;
    }
    
    bool is_counter_clockwise() const {
        float sum = 0;
        for (size_t i = 0; i < vertices_.size(); ++i) {
            size_t j = (i + 1) % vertices_.size();
            sum += (vertices_[j].x - vertices_[i].x) * (vertices_[j].y + vertices_[i].y);
        }
        return sum < 0;
    }
    
    std::vector<Vec2> vertices_;
};

// =============================================================================
// Validation helpers
// =============================================================================

namespace schema {

struct ValidationError {
    std::string code;
    std::string message;
};

using ValidationErrors = std::vector<ValidationError>;

// Validation constants
constexpr float MIN_FLOOR_HEIGHT_M = 1.5f;
constexpr float MAX_FLOOR_HEIGHT_M = 10.0f;
constexpr float MIN_DOOR_WIDTH_M = 0.5f;
constexpr float MAX_DOOR_WIDTH_M = 5.0f;
constexpr float BOUNDARY_LAYER_M = 0.15f;
constexpr int MAX_CAPACITY_PER_M2 = 5;

inline bool validate_height(float height_m, ValidationErrors& errors) {
    if (height_m < MIN_FLOOR_HEIGHT_M || height_m > MAX_FLOOR_HEIGHT_M) {
        errors.push_back({"H001", "Floor height must be between " + std::to_string(MIN_FLOOR_HEIGHT_M) + " and " + std::to_string(MAX_FLOOR_HEIGHT_M) + "m"});
        return false;
    }
    return true;
}

inline bool validate_door_width(float width_m, ValidationErrors& errors) {
    if (width_m < MIN_DOOR_WIDTH_M || width_m > MAX_DOOR_WIDTH_M) {
        errors.push_back({"D001", "Door width must be between " + std::to_string(MIN_DOOR_WIDTH_M) + " and " + std::to_string(MAX_DOOR_WIDTH_M) + "m"});
        return false;
    }
    return true;
}

inline bool validate_capacity(int capacity, ValidationErrors& errors) {
    if (capacity < 0 || capacity > 100000) {
        errors.push_back({"C001", "Room capacity must be between 0 and 100000"});
        return false;
    }
    return true;
}

} // namespace schema
} // namespace geometry
} // namespace evacsim
