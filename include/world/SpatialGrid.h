#pragma once

#include <vector>

#include "raylib.h"

namespace elymon {

// Uniform grid of entity ids bucketed by their centre point. Queries return the
// ids of every cell that touches the area; callers expand the area by the
// largest entity radius they care about.
class SpatialGrid {
public:
    void Init(float worldWidth, float worldHeight, float cellSize);
    void Clear();
    void Insert(int id, Vector2 position);

    // Appends candidate ids to `out` (does not clear it).
    void Query(Rectangle area, std::vector<int>& out) const;

    int Columns() const { return columns_; }
    int Rows() const { return rows_; }
    float CellSize() const { return cellSize_; }

private:
    int CellCoord(float value, int count) const;

    float cellSize_ = 256.0f;
    float width_ = 0.0f;
    float height_ = 0.0f;
    int columns_ = 0;
    int rows_ = 0;
    std::vector<std::vector<int>> cells_;
};

}  // namespace elymon
