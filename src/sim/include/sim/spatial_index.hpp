// =============================================================================
// EVAC-SIM: Spatial Index
// =============================================================================
//
// Minimal stub for Phase 1 compilation.
// Full spatial indexing in Phase 3 (SPEC.md §11.5).
//
// =============================================================================

#pragma once

#include "core/types.hpp"
#include <vector>
#include <unordered_map>
#include <cstdint>
#include <limits>
#include <algorithm>

namespace evacsim {

// =============================================================================
// Spatial Index
// =============================================================================

template<typename T>
class SpatialIndex {
public:
    SpatialIndex() = default;
    
    void insert(uint32_t id, const Vec2& position, const T& item) {
        items_[id] = item;
        positions_[id] = position;
    }
    
    void remove(uint32_t id) {
        items_.erase(id);
        positions_.erase(id);
    }
    
    void update_position(uint32_t id, const Vec2& new_position) {
        positions_[id] = new_position;
    }
    
    std::vector<uint32_t> query_radius(const Vec2& center, float radius) const {
        std::vector<uint32_t> results;
        float r2 = radius * radius;
        for (const auto& [id, pos] : positions_) {
            Vec2 diff = pos - center;
            if (diff.length_squared() <= r2) {
                results.push_back(id);
            }
        }
        return results;
    }
    
    size_t size() const { return items_.size(); }
    bool empty() const { return items_.empty(); }
    
private:
    std::unordered_map<uint32_t, T> items_;
    std::unordered_map<uint32_t, Vec2> positions_;
};

// Typedef for common use
template<typename T>
using UniformGrid = SpatialIndex<T>;

} // namespace evacsim
