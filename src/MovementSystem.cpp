#include "../include/Systems/MovementSystem.h"
#include <cassert>
#include <algorithm>

MovementSystem::MovementSystem(ECS& ecs_, Map& map_) : ecs(ecs_), map(map_) {}

void MovementSystem::update(float dt) {
    for (auto e : ecs.allEntities()) {
        if (!ecs.isAlive(e)) continue;
        processEntity(e, dt);
    }
}

void MovementSystem::processEntity(Entity e, float dt) {
    if (!ecs.isAlive(e)) return;
    auto& pos = ecs.getPosition(e);
    auto& vel = ecs.getVelocity(e);
    float terrainMove = map.movementMultiplier(map.terrainAt(pos.x, pos.y));
    pos.x += vel.vx * dt * terrainMove;
    pos.y += vel.vy * dt * terrainMove;

    const float maxX = static_cast<float>(map.getWidth() - 1);
    const float maxY = static_cast<float>(map.getHeight() - 1);
    if (pos.x < 0.0f || pos.x > maxX) {
        vel.vx *= -0.65f;
        pos.x = std::max(0.0f, std::min(maxX, pos.x));
    }
    if (pos.y < 0.0f || pos.y > maxY) {
        vel.vy *= -0.65f;
        pos.y = std::max(0.0f, std::min(maxY, pos.y));
    }
}