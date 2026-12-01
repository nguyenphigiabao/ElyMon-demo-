#include "world/SpatialGrid.h"

#include <algorithm>
#include <cmath>

namespace elymon {

void SpatialGrid::Init(float worldWidth, float worldHeight, float cellSize) {
    cellSize_ = std::max(1.0f, cellSize);
    width_ = std::max(1.0f, worldWidth);
    height_ = std::max(1.0f, worldHeight);
    columns_ = std::max(1, static_cast<int>(std::ceil(width_ / cellSize_)));
    rows_ = std::max(1, static_cast<int>(std::ceil(height_ / cellSize_)));
    cells_.assign(static_cast<std::size_t>(columns_ * rows_), {});
}

void SpatialGrid::Clear() {
    for (auto& cell : cells_) cell.clear();
}

int SpatialGrid::CellCoord(float value, int count) const {
    return std::clamp(static_cast<int>(std::floor(value / cellSize_)), 0, count - 1);
}

void SpatialGrid::Insert(int id, Vector2 position) {
    if (cells_.empty()) return;
    const int cx = CellCoord(position.x, columns_);
    const int cy = CellCoord(position.y, rows_);
    cells_[static_cast<std::size_t>(cy * columns_ + cx)].push_back(id);
}

void SpatialGrid::Query(Rectangle area, std::vector<int>& out) const {
    if (cells_.empty()) return;
    if (area.x > width_ || area.y > height_ || area.x + area.width < 0.0f || area.y + area.height < 0.0f) return;

    const int x0 = CellCoord(area.x, columns_);
    const int x1 = CellCoord(area.x + area.width, columns_);
    const int y0 = CellCoord(area.y, rows_);
    const int y1 = CellCoord(area.y + area.height, rows_);
    for (int y = y0; y <= y1; ++y) {
        for (int x = x0; x <= x1; ++x) {
            const auto& cell = cells_[static_cast<std::size_t>(y * columns_ + x)];
            out.insert(out.end(), cell.begin(), cell.end());
        }
    }
}

}  // namespace elymon
