#pragma once
#include "Entity.h"
#include <vector>
#include <cmath>
#include <unordered_map>
#include <algorithm>

// Simple spatial hash grid for 2D proximity queries.
// Cells store Entity ids. Build the grid each frame (cheap) and query neighbors.
class SpatialHash {
public:
    // width/height in world units, cellSize chooses grid resolution
    SpatialHash(int width = 80, int height = 24, float cellSize = 4.0f)
        : worldWidth(width), worldHeight(height), cellSize(cellSize)
    {
        cols = std::max(1, static_cast<int>(std::ceil(worldWidth / cellSize)));
        rows = std::max(1, static_cast<int>(std::ceil(worldHeight / cellSize)));
        cells.resize(static_cast<size_t>(cols) * rows);
    }

    // clear the grid (keep capacity)
    void clear() {
        for (auto& c : cells) c.clear();
    }

    // insert an entity at world position x,y
    void insert(Entity e, float x, float y) {
        int cx = static_cast<int>(std::floor(x / cellSize));
        int cy = static_cast<int>(std::floor(y / cellSize));
        if (cx < 0) cx = 0;
        if (cy < 0) cy = 0;
        if (cx >= cols) cx = cols - 1;
        if (cy >= rows) cy = rows - 1;
        cells[static_cast<size_t>(cx + cy * cols)].push_back(e);
    }

    // build grid from ECS positions (clears previous contents)
    // note: ECS must expose allEntities() and getPosition(e)
    template<typename ECS_t>
    void build(ECS_t& ecs) {
        clear();
        for (auto e : ecs.allEntities()) {
            if (!ecs.isAlive(e)) continue;
            // assume entity with a valid position (Phase2 ECS ensures capacity on create)
            auto pos = ecs.getPosition(e);
            insert(e, pos.x, pos.y);
        }
    }

    // query for candidate entities within radius r (returns candidate list, may include entities outside exact radius)
    // This returns all entities located in grid cells overlapping the query circle.
    std::vector<Entity> queryRadius(float x, float y, float radius) const {
        std::vector<Entity> out;
        int minCx = static_cast<int>(std::floor((x - radius) / cellSize));
        int minCy = static_cast<int>(std::floor((y - radius) / cellSize));
        int maxCx = static_cast<int>(std::floor((x + radius) / cellSize));
        int maxCy = static_cast<int>(std::floor((y + radius) / cellSize));

        if (minCx < 0) minCx = 0;
        if (minCy < 0) minCy = 0;
        if (maxCx >= cols) maxCx = cols - 1;
        if (maxCy >= rows) maxCy = rows - 1;

        for (int cy = minCy; cy <= maxCy; ++cy) {
            for (int cx = minCx; cx <= maxCx; ++cx) {
                const auto& cell = cells[static_cast<size_t>(cx + cy * cols)];
                for (auto ent : cell) out.push_back(ent);
            }
        }
        return out;
    }

    int getCols() const { return cols; }
    int getRows() const { return rows; }
    float getCellSize() const { return cellSize; }

private:
    int worldWidth;
    int worldHeight;
    float cellSize;
    int cols;
    int rows;
    std::vector<std::vector<Entity>> cells;
};