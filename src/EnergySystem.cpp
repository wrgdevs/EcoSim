#include <algorithm>
#include "../include/Systems/EnergySystem.h"
#include "../include/MathUtils.h"

EnergySystem::EnergySystem(ECS& ecs_) : ecs(ecs_) {}

void EnergySystem::update(float dt, std::vector<Entity>& toRemove) {
    for (auto e : ecs.allEntities()) {
        if (!ecs.isAlive(e)) continue;
        processEntity(e, dt, toRemove);
    }
}

void EnergySystem::processEntity(Entity e, float dt, std::vector<Entity>& localToRemove) {
    if (!ecs.isAlive(e)) return;
    auto& energy = ecs.getEnergy(e);
    auto& age = ecs.getAge(e);

    SpeciesType sp = ecs.getSpecies(e);

    // Plants are renewable resources: they slowly mature instead of acting as
    // one-shot static dots. This gives prey a stable food source and makes the
    // ecosystem cycle instead of collapsing in the first few seconds.
    if (sp == SpeciesType::Plant) {
        auto& food = ecs.getFood(e);
        food.nutrition = std::min(food.maxNutrition, food.nutrition + food.growthRate * dt);
        age.age += 1;
        if (age.age > age.lifespan) {
            localToRemove.push_back(e);
        }
        return;
    }

    float metabolism = ecs.getTraits(e).metabolism;
    float speed = ecs.getTraits(e).speed;
    float vision = ecs.getTraits(e).vision;

    // Movement/vision are useful traits, but they should have a survival cost.
    // The constants are intentionally gentle so agents can live long enough for
    // predation, feeding and reproduction loops to be visible.
    const float baseCostPerSecond = (sp == SpeciesType::Predator) ? 0.32f : 0.22f;
    const float movementCost = speed * 0.18f;
    const float visionCost = vision * 0.006f;
    energy.value -= (baseCostPerSecond + movementCost + visionCost) * metabolism * dt;

    // Avoid absurd energy hoarding after several lucky meals.
    float cap = (sp == SpeciesType::Predator) ? 320.0f : 240.0f;
    energy.value = std::min(energy.value, cap);

    age.age += 1;
    if (energy.value <= 0.0f || age.age > age.lifespan) {
        localToRemove.push_back(e);
    }
}