#pragma once
#include "../ECS.h"
#include "../SpatialHash.h"
#include <vector>

class InteractionSystem {
public:
    InteractionSystem(ECS& ecs);
    void update(std::vector<Entity>& toRemove, const SpatialHash& grid); // single-threaded wrapper
    void processEntity(Entity e, std::vector<Entity>& localToRemove, const SpatialHash& grid);

private:
    Entity findNearestInGrid(float x, float y, SpeciesType target, float radius, const SpatialHash& grid);
    ECS& ecs;
};