#include "../include/Systems/AISystem.h"
#include <algorithm>
#include <random>
#include <functional>
#include <thread>
#include <cmath>

AISystem::AISystem(ECS& ecs_, Map& map_) : ecs(ecs_), map(map_), rng(rd()) {}

void AISystem::update(float dt, const SpatialHash& grid) {
    for (auto e : ecs.allEntities()) {
        if (!ecs.isAlive(e)) continue;
        processEntity(e, dt, grid);
    }
}

void AISystem::processEntity(Entity e, float dt, const SpatialHash& grid) {
    if (!ecs.isAlive(e)) return;

    SpeciesType sp = ecs.getSpecies(e);
    if (sp == SpeciesType::None || sp == SpeciesType::Plant) return;

    auto& pos = ecs.getPosition(e);
    auto& vel = ecs.getVelocity(e);
    auto& energy = ecs.getEnergy(e);
    auto& state = ecs.getState(e);
    auto& traits = ecs.getTraits(e);

    thread_local std::mt19937 localRng(
        std::random_device{}() ^ static_cast<unsigned>(std::hash<std::thread::id>{}(std::this_thread::get_id())));
    std::uniform_real_distribution<float> prob(0.0f, 1.0f);
    std::uniform_real_distribution<float> angle(0.0f, 6.2831853f);

    auto wander = [&]() {
        float a = angle(localRng);
        vel.vx = std::cos(a) * traits.speed * 0.45f;
        vel.vy = std::sin(a) * traits.speed * 0.45f;
        state.state = AIState::Wandering;
    };

    if (prob(localRng) < 0.006f) wander();

    if (map.terrainAt(pos.x, pos.y) == TerrainType::Water && prob(localRng) < 0.60f) {
        auto dir = normalize(pos.x - map.getWidth() * 0.5f, pos.y - map.getHeight() * 0.5f);
        vel.vx = dir.first * traits.speed;
        vel.vy = dir.second * traits.speed;
        state.state = AIState::Searching;
        return;
    }

    if (sp == SpeciesType::Prey) {
        float localVision = traits.vision * map.visionMultiplier(map.terrainAt(pos.x, pos.y));
        Entity predator = findNearestInGrid(pos.x, pos.y, SpeciesType::Predator, localVision, grid);
        if (predator != INVALID_ENTITY) {
            auto& ppos = ecs.getPosition(predator);
            auto dir = normalize(pos.x - ppos.x, pos.y - ppos.y);
            vel.vx = dir.first * traits.speed;
            vel.vy = dir.second * traits.speed;
            state.state = AIState::Fleeing;
            return;
        }
        if (energy.value > traits.reproductionThreshold * 0.92f) {
            vel.vx *= 0.72f;
            vel.vy *= 0.72f;
            state.state = AIState::Resting;
            return;
        }
        if (energy.value < 115.0f) {
            Entity food = findNearestInGrid(pos.x, pos.y, SpeciesType::Plant, localVision, grid);
            if (food != INVALID_ENTITY) {
                auto& fpos = ecs.getPosition(food);
                auto dir = normalize(fpos.x - pos.x, fpos.y - pos.y);
                vel.vx = dir.first * traits.speed;
                vel.vy = dir.second * traits.speed;
                state.state = AIState::Searching;
                return;
            }
        }
        if (prob(localRng) < 0.015f) wander();
        else {
            vel.vx *= 0.94f;
            vel.vy *= 0.94f;
            state.state = AIState::Idle;
        }
        return;
    }

    if (sp == SpeciesType::Predator) {
        if (energy.value > traits.reproductionThreshold * 1.05f) {
            vel.vx *= 0.70f;
            vel.vy *= 0.70f;
            state.state = AIState::Resting;
            return;
        }
        float localVision = traits.vision * map.visionMultiplier(map.terrainAt(pos.x, pos.y));
        Entity prey = findNearestInGrid(pos.x, pos.y, SpeciesType::Prey, localVision, grid);
        if (prey != INVALID_ENTITY && energy.value < traits.reproductionThreshold * 0.98f) {
            auto& ppos = ecs.getPosition(prey);
            auto dir = normalize(ppos.x - pos.x, ppos.y - pos.y);
            vel.vx = dir.first * traits.speed;
            vel.vy = dir.second * traits.speed;
            state.state = AIState::Hunting;
            return;
        }
        if (prob(localRng) < 0.010f) wander();
        else {
            vel.vx *= 0.92f;
            vel.vy *= 0.92f;
            state.state = AIState::Idle;
        }
    }
}

Entity AISystem::findNearestInGrid(float x, float y, SpeciesType target, float vision, const SpatialHash& grid) {
    auto candidates = grid.queryRadius(x, y, vision);
    Entity best = INVALID_ENTITY;
    float bestSq = vision * vision;

    for (auto cand : candidates) {
        if (!ecs.isAlive(cand)) continue;
        if (ecs.getSpecies(cand) != target) continue;
        auto& cpos = ecs.getPosition(cand);
        float d2 = distanceSq(x, y, cpos.x, cpos.y);
        if (d2 <= bestSq) {
            bestSq = d2;
            best = cand;
        }
    }
    return best;
}