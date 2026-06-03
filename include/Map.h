#pragma once
#include <random>
#include <utility>
#include <cmath>
#include <vector>
#include <algorithm>

// World terrain turns the old flat grid into a real habitat map.
enum class TerrainType {
    Plains = 0,
    Forest,
    Water,
    Mountain
};

class Map {
public:
    Map(int width = 80, int height = 24)
        : width(width), height(height), rndDev(), rndEngine(rndDev()) {
        generateTerrain();
    }

    int getWidth() const { return width; }
    int getHeight() const { return height; }

    void generateTerrain(unsigned int seedValue = 0) {
        if (seedValue != 0) rndEngine.seed(seedValue);
        terrain.assign(width * height, TerrainType::Plains);

        const float cx1 = width * 0.22f, cy1 = height * 0.35f;
        const float cx2 = width * 0.73f, cy2 = height * 0.58f;
        const float waterCx = width * 0.50f, waterCy = height * 0.50f;
        const float mountCx = width * 0.82f, mountCy = height * 0.23f;

        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                float nx = static_cast<float>(x) / std::max(1, width);
                float ny = static_cast<float>(y) / std::max(1, height);
                float wave = 0.5f + 0.5f * std::sin(nx * 17.0f + ny * 9.0f) * std::cos(nx * 6.0f - ny * 13.0f);
                float dForest1 = std::hypot(x - cx1, y - cy1);
                float dForest2 = std::hypot(x - cx2, y - cy2);
                float dWater = std::hypot((x - waterCx) * 0.70f, (y - waterCy) * 1.35f);
                float dMount = std::hypot((x - mountCx) * 1.10f, (y - mountCy) * 0.90f);

                TerrainType t = TerrainType::Plains;
                if (dWater < height * 0.20f || (std::abs(y - height * 0.52f) < 1.2f && x > width * 0.25f && x < width * 0.75f)) {
                    t = TerrainType::Water;
                } else if (dMount < height * 0.23f || (x > width * 0.77f && y < height * 0.28f && wave > 0.43f)) {
                    t = TerrainType::Mountain;
                } else if (dForest1 < height * 0.33f || dForest2 < height * 0.27f || wave > 0.78f) {
                    t = TerrainType::Forest;
                }
                terrain[y * width + x] = t;
            }
        }
    }

    TerrainType terrainAt(int x, int y) const {
        x = std::max(0, std::min(width - 1, x));
        y = std::max(0, std::min(height - 1, y));
        return terrain.empty() ? TerrainType::Plains : terrain[y * width + x];
    }
    TerrainType terrainAt(float x, float y) const { return terrainAt(static_cast<int>(x), static_cast<int>(y)); }

    const char* terrainName(TerrainType t) const {
        switch (t) {
        case TerrainType::Plains: return "Plains";
        case TerrainType::Forest: return "Forest";
        case TerrainType::Water: return "Water";
        case TerrainType::Mountain: return "Mountain";
        default: return "Unknown";
        }
    }

    float movementMultiplier(TerrainType t) const {
        switch (t) {
        case TerrainType::Forest: return 0.78f;
        case TerrainType::Water: return 0.42f;
        case TerrainType::Mountain: return 0.58f;
        default: return 1.0f;
        }
    }

    float plantGrowthMultiplier(TerrainType t) const {
        switch (t) {
        case TerrainType::Forest: return 1.55f;
        case TerrainType::Water: return 0.35f;
        case TerrainType::Mountain: return 0.50f;
        default: return 1.0f;
        }
    }

    float visionMultiplier(TerrainType t) const {
        switch (t) {
        case TerrainType::Forest: return 0.72f;
        case TerrainType::Mountain: return 1.15f;
        case TerrainType::Water: return 0.90f;
        default: return 1.0f;
        }
    }

    bool isGoodPlantCell(float x, float y) const {
        auto t = terrainAt(x, y);
        return t == TerrainType::Forest || t == TerrainType::Plains;
    }

    // clamp position inside bounds (no wrap)
    void clamp(float& x, float& y) const {
        if (x < 0) x = 0;
        if (y < 0) y = 0;
        if (x >= width) x = static_cast<float>(width - 1);
        if (y >= height) y = static_cast<float>(height - 1);
    }

    std::pair<float, float> randomPos() {
        std::uniform_real_distribution<float> dx(0.0f, static_cast<float>(width - 1));
        std::uniform_real_distribution<float> dy(0.0f, static_cast<float>(height - 1));
        return { dx(rndEngine), dy(rndEngine) };
    }

    std::pair<float, float> randomLandPos() {
        for (int i = 0; i < 40; ++i) {
            auto p = randomPos();
            if (terrainAt(p.first, p.second) != TerrainType::Water) return p;
        }
        return randomPos();
    }

    std::pair<float, float> randomPlantPos() {
        for (int i = 0; i < 60; ++i) {
            auto p = randomPos();
            if (isGoodPlantCell(p.first, p.second)) return p;
        }
        return randomLandPos();
    }

    // random unit velocity in direction with given speed
    std::pair<float, float> randomVelocity(float speed = 0.5f) {
        std::uniform_real_distribution<float> ang(0.0f, 2.0f * 3.14159265358979323846f);
        float a = ang(rndEngine);
        return { std::cos(a) * speed, std::sin(a) * speed };
    }

    void seed(unsigned int s) { rndEngine.seed(s); generateTerrain(s); }

private:
    int width;
    int height;
    std::vector<TerrainType> terrain;
    std::random_device rndDev;
    std::mt19937 rndEngine;
};
