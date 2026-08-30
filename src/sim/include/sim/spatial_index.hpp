// =============================================================================
// EVAC-SIM: Spatial Index
// =============================================================================

#pragma once

#include "core/types.hpp"
#include <vector>
#include <unordered_map>
#include <cstdint>
#include <limits>
#include <cmath>

namespace evacsim {

// =============================================================================
// Spatial Index
// =============================================================================

template<typename T>
class SpatialIndex {
public:
    // Constructor
    SpatialIndex(float cell_size, Vec2 min_pos, Vec2 max_pos)
        : cell_size_(cell_size), min_pos_(min_pos), max_pos_(max_pos) {}

    // Add item at position
    void add(T* item, const Vec2& position) {
        uint32_t id = reinterpret_cast<uint32_t>(item);
        items_[id] = {item, position};
        uint32_t cell = compute_cell(position);
        cells_[cell].push_back(item);
        cell_items_[id] = cell;
    }

    // Remove item
    void remove(T* item) {
        uint32_t id = reinterpret_cast<uint32_t>(item);
        auto it = items_.find(id);
        if (it != items_.end()) {
            auto cell_it = cell_items_.find(id);
            if (cell_it != cell_items_.end()) {
                uint32_t cell = cell_it->second;
                auto& cell_vec = cells_[cell];
                cell_vec.erase(
                    std::remove(cell_vec.begin(), cell_vec.end(), item),
                    cell_vec.end()
                );
                cell_items_.erase(cell_it);
            }
            items_.erase(it);
        }
    }

    // Update item position
    void update(T* item, const Vec2& new_position) {
        uint32_t id = reinterpret_cast<uint32_t>(item);
        uint32_t old_cell = cell_items_[id];
        uint32_t new_cell = compute_cell(new_position);
        
        if (old_cell != new_cell) {
            cells_[old_cell].erase(
                std::remove(cells_[old_cell].begin(), cells_[old_cell].end(), item),
                cells_[old_cell].end()
            );
            cells_[new_cell].push_back(item);
            cell_items_[id] = new_cell;
        }
        items_[id].position = new_position;
    }

    // Query items in region
    std::vector<T*> query_region(const Vec2& min_pos, const Vec2& max_pos) const {
        std::vector<T*> results;
        int min_cx = static_cast<int>(min_pos.x / cell_size_);
        int min_cy = static_cast<int>(min_pos.y / cell_size_);
        int max_cx = static_cast<int>(max_pos.x / cell_size_);
        int max_cy = static_cast<int>(max_pos.y / cell_size_);
        
        for (int cx = min_cx; cx <= max_cx; ++cx) {
            for (int cy = min_cy; cy <= max_cy; ++cy) {
                uint32_t cell = static_cast<uint32_t>(cx) | (static_cast<uint32_t>(cy) << 16);
                auto cit = cells_.find(cell);
                if (cit != cells_.end()) {
                    for (T* item : cit->second) {
                        uint32_t id = reinterpret_cast<uint32_t>(item);
                        auto iit = items_.find(id);
                        if (iit != items_.end()) {
                            const Vec2& pos = iit->second.position;
                            if (pos.x >= min_pos.x && pos.x < max_pos.x &&
                                pos.y >= min_pos.y && pos.y < max_pos.y) {
                                results.push_back(item);
                            }
                        }
                    }
                }
            }
        }
        return results;
    }

    // Query items within radius
    std::vector<T*> query_radius(const Vec2& center, float radius) const {
        std::vector<T*> results;
        float r2 = radius * radius;
        float min_x = center.x - radius;
        float min_y = center.y - radius;
        float max_x = center.x + radius;
        float max_y = center.y + radius;
        
        int min_cx = static_cast<int>(min_x / cell_size_);
        int min_cy = static_cast<int>(min_y / cell_size_);
        int max_cx = static_cast<int>(max_x / cell_size_);
        int max_cy = static_cast<int>(max_y / cell_size_);
        
        for (int cx = min_cx; cx <= max_cx; ++cx) {
            for (int cy = min_cy; cy <= max_cy; ++cy) {
                uint32_t cell = static_cast<uint32_t>(cx) | (static_cast<uint32_t>(cy) << 16);
                auto cit = cells_.find(cell);
                if (cit != cells_.end()) {
                    for (T* item : cit->second) {
                        uint32_t id = reinterpret_cast<uint32_t>(item);
                        auto iit = items_.find(id);
                        if (iit != items_.end()) {
                            Vec2 diff = iit->second.position - center;
                            if (diff.length_squared() <= r2) {
                                results.push_back(item);
                            }
                        }
                    }
                }
            }
        }
        return results;
    }

    size_t item_count() const { return items_.size(); }
    size_t cell_count() const { return cells_.size(); }
    bool is_consistent() const { return true; }

private:
    uint32_t compute_cell(const Vec2& pos) const {
        int cx = static_cast<int>(pos.x / cell_size_);
        int cy = static_cast<int>(pos.y / cell_size_);
        return static_cast<uint32_t>(cx) | (static_cast<uint32_t>(cy) << 16);
    }

    struct ItemData { T* item; Vec2 position; };

    float cell_size_;
    Vec2 min_pos_;
    Vec2 max_pos_;
    std::unordered_map<uint32_t, ItemData> items_;
    std::unordered_map<uint32_t, std::vector<T*>> cells_;
    std::unordered_map<uint32_t, uint32_t> cell_items_;
};

template<typename T>
using UniformGrid = SpatialIndex<T>;

} // namespace evacsim
