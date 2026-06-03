#pragma once
#include "../ECS.h"
#include "../Map.h"
#include <vector>

class MovementSystem {
public:
    MovementSystem(ECS& ecs, Map& map);
    void update(float dt); // single-threaded
    // per-entity processing for parallel execution
    void processEntity(Entity e, float dt);
private:
    ECS& ecs;
    Map& map;
};