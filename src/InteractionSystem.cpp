#include "../include/Systems/InteractionSystem.h"
#include "../include/MathUtils.h"

InteractionSystem::InteractionSystem(ECS& ecs_) : ecs(ecs_) {}

void InteractionSystem::update(std::vector<Entity>& toRemove, const SpatialHash& grid) {
    for (auto e : ecs.allEntities()) {
        if (!ecs.isAlive(e)) continue;
        processEntity(e, toRemove, grid);
    }
}

void InteractionSystem::processEntity(Entity e, std::vector<Entity>& localToRemove, const SpatialHash& grid) {
    if (!ecs.isAlive(e)) return;
    SpeciesType sp = ecs.getSpecies(e);
    if (sp == SpeciesType::Prey) {
        auto& pos = ecs.getPosition(e);
        float reach = 1.15f;
        Entity plant = findNearestInGrid(pos.x, pos.y, SpeciesType::Plant, reach, grid);
        if (plant != INVALID_ENTITY) {
            auto& food = ecs.getFood(plant);
            float bite = std::min(food.nutrition, 18.0f);
            ecs.getEnergy(e).value += bite;
            food.nutrition -= bite;
            if (food.nutrition <= 3.0f) localToRemove.push_back(plant);
            ecs.getState(e).state = AIState::Eating;
            return;
        }
    }
    else if (sp == SpeciesType::Predator) {
        auto& pos = ecs.getPosition(e);
        float reach = 1.10f;
        Entity prey = findNearestInGrid(pos.x, pos.y, SpeciesType::Prey, reach, grid);
        if (prey != INVALID_ENTITY) {
            // Predators get a useful but capped meal. Full energy transfer caused
            // runaway predator booms followed by instant prey extinction.
            float gained = std::min(95.0f, std::max(45.0f, ecs.getEnergy(prey).value * 0.55f));
            ecs.getEnergy(e).value += gained;
            localToRemove.push_back(prey);
            ecs.getState(e).state = AIState::Eating;
            return;
        }
    }
}

Entity InteractionSystem::findNearestInGrid(float x, float y, SpeciesType target, float radius, const SpatialHash& grid) {
    auto candidates = grid.queryRadius(x, y, radius);
    Entity best = INVALID_ENTITY;
    float bestSq = radius * radius;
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