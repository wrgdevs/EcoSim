#pragma once
#include "../ECS.h"
#include "../Map.h"
#include <iostream>
#include <iomanip>
#include <vector>
#include <string>

class RenderingSystem {
public:
    RenderingSystem(ECS& ecs, Map& map);
    void render();

private:
    ECS& ecs;
    Map& map;
};