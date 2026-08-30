// =============================================================================
// EVAC-SIM: Uniform Spatial Grid
// =============================================================================
//
// This file provides the UniformGrid class for O(1) spatial queries.
// It divides 2D space into uniform cells for fast neighbor queries.
//
// Used for:
//   - Agent neighbor queries in steering mode
//   - Spatial queries for collision detection
//   - Density calculations
//
// Determinism: Grid is purely a query optimization, results must match
//             the unsorted O(n) brute-force approach.
//
// =============================================================================

#pragma once

#include <evac-sim/types.hpp>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <cmath>

namespace evacsim {

// =============================================================================
// UniformGrid
// =============================================================================

template<typename T>
class UniformGrid {
public:
    using Item = T;
    using ItemPtr = T*;
    using ItemVec = std::vector<ItemPtr>;

    /**
     * @brief Construct a uniform spatial grid
     * @param cell_size Size of each grid cell (meters)
     * @param bounds World bounds for the grid
     */
    UniformGrid(float32 cell_size, const Vec2& min_bound, const Vec2& max_bound)
        : cell_size_(cell_size)
        , min_bound_(min_bound)
        , max_bound_(max_bound) {

        // Calculate grid dimensions
        Vec2 extents = max_bound - min_bound;
        grid_width_ = static_cast<int32>(std::ceil(extents.x / cell_size)) + 1;
        grid_height_ = static_cast<int32>(std::ceil(extents.y / cell_size)) + 1;
    }

    // =======================================================================
    // Configuration
    // =======================================================================

    float32 cell_size() const { return cell_size_; }
    int32 grid_width() const { return grid_width_; }
    int32 grid_height() const { return grid_height_; }
    Vec2 min_bound() const { return min_bound_; }
    Vec2 max_bound() const { return max_bound_; }

    // =======================================================================
    // Cell Management
    // =======================================================================

    /**
     * @brief Add an item to the grid at a given position
     * @param item Pointer to the item
     * @param position Position of the item
     */
    void add(ItemPtr item, const Vec2& position) {
        int32 cx, cy;
        if (!world_to_cell(position, cx, cy)) {
            return;  // Out of bounds
        }

        int64 key = cell_key(cx, cy);
        cells_[key].push_back(item);
        item_positions_[item] = position;
        item_cells_[item] = key;
    }

    /**
     * @brief Remove an item from the grid
     * @param item Pointer to the item
     */
    void remove(ItemPtr item) {
        auto pos_it = item_positions_.find(item);
        if (pos_it == item_positions_.end()) {
            return;  // Item not in grid
        }

        auto cell_it = item_cells_.find(item);
        if (cell_it != item_cells_.end()) {
            int64 key = cell_it->second;
            auto& cell = cells_[key];
            auto it = std::find(cell.begin(), cell.end(), item);
            if (it != cell.end()) {
                cell.erase(it);
            }
            item_cells_.erase(cell_it);
        }

        item_positions_.erase(pos_it);
    }

    /**
     * @brief Update an item's position
     * @param item Pointer to the item
     * @param new_position New position
     */
    void update(ItemPtr item, const Vec2& new_position) {
        remove(item);
        add(item, new_position);
    }

    /**
     * @brief Clear all items from the grid
     */
    void clear() {
        cells_.clear();
        item_positions_.clear();
        item_cells_.clear();
    }

    // =======================================================================
    // Queries
    // =======================================================================

    /**
     * @brief Get items in a rectangular region
     * @param min_pt Minimum corner of region
     * @param max_pt Maximum corner of region
     * @return Vector of item pointers in the region
     */
    ItemVec query_region(const Vec2& min_pt, const Vec2& max_pt) const {
        ItemVec result;

        int32 min_cx, min_cy, max_cx, max_cy;
        if (!world_to_cell(min_pt, min_cx, min_cy)) return result;
        if (!world_to_cell(max_pt, max_cx, max_cy)) return result;

        // Clamp to grid bounds
        min_cx = std::max(0, min_cx);
        min_cy = std::max(0, min_cy);
        max_cx = std::min(grid_width_ - 1, max_cx);
        max_cy = std::min(grid_height_ - 1, max_cy);

        // Collect items from all cells in range
        for (int32 cy = min_cy; cy <= max_cy; ++cy) {
            for (int32 cx = min_cx; cx <= max_cx; ++cx) {
                int64 key = cell_key(cx, cy);
                auto it = cells_.find(key);
                if (it != cells_.end()) {
                    for (ItemPtr item : it->second) {
                        const Vec2& pos = item_positions_.at(item);
                        if (pos.x >= min_pt.x && pos.x <= max_pt.x &&
                            pos.y >= min_pt.y && pos.y <= max_pt.y) {
                            result.push_back(item);
                        }
                    }
                }
            }
        }

        return result;
    }

    /**
     * @brief Get items within a radius of a point
     * @param center Center of the query circle
     * @param radius Radius of the query circle
     * @return Vector of item pointers within the radius
     */
    ItemVec query_radius(const Vec2& center, float32 radius) const {
        ItemVec result;
        float32 radius_sq = radius * radius;

        // Calculate cell range
        int32 min_cx, min_cy, max_cx, max_cy;
        Vec2 min_pt(center.x - radius, center.y - radius);
        Vec2 max_pt(center.x + radius, center.y + radius);

        if (!world_to_cell(min_pt, min_cx, min_cy)) return result;
        if (!world_to_cell(max_pt, max_cx, max_cy)) return result;

        // Clamp to grid bounds
        min_cx = std::max(0, min_cx);
        min_cy = std::max(0, min_cy);
        max_cx = std::min(grid_width_ - 1, max_cx);
        max_cy = std::min(grid_height_ - 1, max_cy);

        // Collect items within radius
        for (int32 cy = min_cy; cy <= max_cy; ++cy) {
            for (int32 cx = min_cx; cx <= max_cx; ++cx) {
                int64 key = cell_key(cx, cy);
                auto it = cells_.find(key);
                if (it != cells_.end()) {
                    for (ItemPtr item : it->second) {
                        const Vec2& pos = item_positions_.at(item);
                        float32 dx = pos.x - center.x;
                        float32 dy = pos.y - center.y;
                        float32 dist_sq = dx * dx + dy * dy;
                        if (dist_sq <= radius_sq) {
                            result.push_back(item);
                        }
                    }
                }
            }
        }

        return result;
    }

    /**
     * @brief Get all items in the grid
     * @return Vector of all item pointers
     */
    ItemVec all_items() const {
        ItemVec result;
        result.reserve(item_positions_.size());
        for (const auto& [item, pos] : item_positions_) {
            (void)pos;
            result.push_back(item);
        }
        return result;
    }

    /**
     * @brief Get items in neighboring cells (including self)
     * @param position Position to query from
     * @return Vector of item pointers in 3x3 neighborhood
     */
    ItemVec query_neighbors(const Vec2& position) const {
        ItemVec result;

        int32 cx, cy;
        if (!world_to_cell(position, cx, cy)) return result;

        // 3x3 neighborhood
        for (int32 dy = -1; dy <= 1; ++dy) {
            for (int32 dx = -1; dx <= 1; ++dx) {
                int32 nx = cx + dx;
                int32 ny = cy + dy;

                if (nx < 0 || nx >= grid_width_ || ny < 0 || ny >= grid_height_) {
                    continue;
                }

                int64 key = cell_key(nx, ny);
                auto it = cells_.find(key);
                if (it != cells_.end()) {
                    for (ItemPtr item : it->second) {
                        result.push_back(item);
                    }
                }
            }
        }

        return result;
    }

    // =======================================================================
    // Statistics
    // =======================================================================

    size_t item_count() const { return item_positions_.size(); }
    size_t cell_count() const { return cells_.size(); }
    size_t max_items_per_cell() const {
        size_t max_count = 0;
        for (const auto& [key, items] : cells_) {
            (void)key;
            max_count = std::max(max_count, items.size());
        }
        return max_count;
    }

    float32 average_items_per_cell() const {
        if (cells_.empty()) return 0.0f;
        return static_cast<float32>(item_count()) / static_cast<float32>(cells_.size());
    }

    // =======================================================================
    // Validation
    // =======================================================================

    bool is_consistent() const {
        // Check item count matches
        if (item_positions_.size() != item_cells_.size()) {
            return false;
        }

        // Check each item is in its recorded cell
        for (const auto& [item, cell_key_val] : item_cells_) {
            const Vec2& pos = item_positions_.at(item);
            int32 cx, cy;
            if (!world_to_cell(pos, cx, cy)) {
                return false;
            }
            if (cell_key(cx, cy) != cell_key_val) {
                return false;
            }
        }

        return true;
    }

private:
    float32 cell_size_;
    int32 grid_width_;
    int32 grid_height_;
    Vec2 min_bound_;
    Vec2 max_bound_;

    // Cell contents: key -> items
    std::unordered_map<int64, std::vector<ItemPtr>> cells_;

    // Item tracking
    std::unordered_map<ItemPtr, Vec2> item_positions_;
    std::unordered_map<ItemPtr, int64> item_cells_;

    // =======================================================================
    // Helper functions
    // =======================================================================

    int64 cell_key(int32 cx, int32 cy) const {
        return (static_cast<int64>(cx) << 32) | static_cast<int64>(cy);
    }

    bool world_to_cell(const Vec2& world, int32& cx, int32& cy) const {
        // Check bounds
        if (world.x < min_bound_.x || world.x > max_bound_.x ||
            world.y < min_bound_.y || world.y > max_bound_.y) {
            return false;
        }

        cx = static_cast<int32>((world.x - min_bound_.x) / cell_size_);
        cy = static_cast<int32>((world.y - min_bound_.y) / cell_size_);

        // Clamp to valid range
        cx = std::max(0, std::min(cx, grid_width_ - 1));
        cy = std::max(0, std::min(cy, grid_height_ - 1));

        return true;
    }

    Vec2 cell_to_world(int32 cx, int32 cy) const {
        return Vec2(
            min_bound_.x + static_cast<float32>(cx) * cell_size_,
            min_bound_.y + static_cast<float32>(cy) * cell_size_
        );
    }
};

// =============================================================================
// Specialized Grid for Agents
// =============================================================================

using AgentGrid = UniformGrid<void>;

}  // namespace evacsim
