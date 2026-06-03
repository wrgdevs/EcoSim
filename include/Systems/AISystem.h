#pragma once
#include "../ECS.h"
#include "../Map.h"
#include "../MathUtils.h"
#include "../SpatialHash.h"
#include <random>

// AISystem uses SpatialHash for neighbor queries.
// Exposes per-entity processing for parallelism.

class AISystem {
public:
    AISystem(ECS& ecs, Map& map);
    void update(float dt, const SpatialHash& grid); // single-threaded wrapper
    void processEntity(Entity e, float dt, const SpatialHash& grid); // per-entity for parallel

private:
    Entity findNearestInGrid(float x, float y, SpeciesType target, float vision, const SpatialHash& grid);

    ECS& ecs;
    Map& map;
    std::random_device rd;
    std::mt19937 rng;
};