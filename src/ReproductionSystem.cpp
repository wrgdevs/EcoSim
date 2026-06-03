#include "../include/Systems/ReproductionSystem.h"
#include <algorithm>
#include <random>
#include <functional>
#include <thread>
#include <cmath>

ReproductionSystem::ReproductionSystem(ECS& ecs_, Map& map_, float mutationProb, float mutationStdDev_)
    : ecs(ecs_), map(map_), rng(rd()), mutationProbability(mutationProb), mutationStdDev(mutationStdDev_)
{
}

void ReproductionSystem::update(int frame, std::vector<Entity>& spawned) {
    // single-threaded fallback: collect spawn requests and then create children
    std::vector<SpawnRequest> local;
    for (auto e : ecs.allEntities()) {
        if (!ecs.isAlive(e)) continue;
        processEntity(e, frame, local);
    }
    // create entities now from local list (main thread)
    for (auto& r : local) {
        Entity child = ecs.createEntity();
        ecs.addPosition(child, r.pos);
        ecs.addVelocity(child, r.vel);
        ecs.addEnergy(child, r.energy);
        ecs.addSpecies(child, r.species);
        ecs.addTraits(child, r.traits);
        ecs.addState(child, State{ AIState::Idle });
        ecs.addAge(child, Age{ 0, 1000 });
        ecs.addReproduction(child, Reproduction{ 0, 30 });
        spawned.push_back(child);
    }
}

void ReproductionSystem::processEntity(Entity e, int frame, std::vector<SpawnRequest>& localSpawn) {
    if (!ecs.isAlive(e)) return;
    SpeciesType sp = ecs.getSpecies(e);
    if (sp == SpeciesType::None || sp == SpeciesType::Plant) return;

    auto& energy = ecs.getEnergy(e);
    auto& traits = ecs.getTraits(e);
    auto& repro = ecs.getReproduction(e);
    auto& age = ecs.getAge(e);

    if (repro.cooldown > 0) {
        repro.cooldown -= 1;
        return;
    }

    // No instant baby explosion: agents need to survive a little while first.
    const int maturityAge = (sp == SpeciesType::Predator) ? 320 : 180;
    if (age.age < maturityAge) return;

    if (energy.value >= traits.reproductionThreshold) {
        // Thread-safe local RNG. The system is called from worker threads in main.
        thread_local std::mt19937 localRng(
            std::random_device{}() ^ static_cast<unsigned>(std::hash<std::thread::id>{}(std::this_thread::get_id())));

        std::uniform_real_distribution<float> offsetDist(-2.0f, 2.0f);
        std::uniform_real_distribution<float> angleDist(0.0f, 6.2831853f);
        std::normal_distribution<float> mutDist(0.0f, mutationStdDev);
        std::bernoulli_distribution mutChance(mutationProbability);

        Position parentPos = ecs.getPosition(e);
        float ox = parentPos.x + offsetDist(localRng);
        float oy = parentPos.y + offsetDist(localRng);
        map.clamp(ox, oy);

        // Energy is not split 50/50 anymore. That old rule made parents hover
        // around starvation. A fixed child investment keeps lineages alive.
        const float childEnergy = (sp == SpeciesType::Predator) ? 85.0f : 60.0f;
        const float parentCost = (sp == SpeciesType::Predator) ? 95.0f : 70.0f;
        energy.value -= parentCost;

        float a = angleDist(localRng);
        float childSpeed = std::max(0.05f, traits.speed * 0.55f);

        SpawnRequest r;
        r.species = sp;
        r.pos = Position{ ox, oy };
        r.vel = Velocity{ std::cos(a) * childSpeed, std::sin(a) * childSpeed };
        r.energy = Energy{ childEnergy };

        Traits childTraits = traits;
        childTraits.generation = traits.generation + 1;
        if (mutChance(localRng)) childTraits.speed += mutDist(localRng);
        if (mutChance(localRng)) childTraits.vision += mutDist(localRng) * 2.0f;
        if (mutChance(localRng)) childTraits.metabolism += mutDist(localRng);
        if (mutChance(localRng)) childTraits.reproductionThreshold += mutDist(localRng) * 20.0f;

        childTraits.speed = std::max(0.12f, std::min(0.75f, childTraits.speed));
        childTraits.vision = std::max(2.5f, std::min(12.0f, childTraits.vision));
        childTraits.metabolism = std::max(0.45f, std::min(1.8f, childTraits.metabolism));
        if (sp == SpeciesType::Predator) childTraits.reproductionThreshold = std::max(180.0f, std::min(280.0f, childTraits.reproductionThreshold));
        else childTraits.reproductionThreshold = std::max(115.0f, std::min(190.0f, childTraits.reproductionThreshold));

        r.traits = childTraits;
        localSpawn.push_back(r);

        repro.cooldown = (sp == SpeciesType::Predator) ? 240 : 120;
        ecs.getState(e).state = AIState::Reproducing;
    }
}