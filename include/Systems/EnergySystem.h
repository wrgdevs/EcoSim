#pragma once
#include "../ECS.h"
#include <vector>

class EnergySystem {
public:
    EnergySystem(ECS& ecs);
    void update(float dt, std::vector<Entity>& toRemove); // single-threaded wrapper
    // processEntity appends to local removal vector if this entity should be removed
    void processEntity(Entity e, float dt, std::vector<Entity>& localToRemove);

private:
    ECS& ecs;
};