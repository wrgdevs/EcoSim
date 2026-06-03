#pragma once
#include "../ECS.h"
#include "../Map.h"
#include <vector>
#include <random>

// Spawn request collects data needed to create child on main thread
struct SpawnRequest {
    SpeciesType species;
    Position pos;
    Velocity vel;
    Energy energy;
    Traits traits;
};

class ReproductionSystem {
public:
    // mutationProb: per-trait chance of mutation (0..1)
    // mutationStdDev: standard deviation for additive Gaussian mutation (applied to normalized trait scale)
    ReproductionSystem(ECS& ecs, Map& map, float mutationProb = 0.2f, float mutationStdDev = 0.03f);

    // single-threaded wrapper (keeps original behavior)
    void update(int frame, std::vector<Entity>& spawned);

    // per-entity parallel worker builds SpawnRequest objects into localSpawn
    void processEntity(Entity e, int frame, std::vector<SpawnRequest>& localSpawn);

    // config setters
    void setMutationProbability(float p) { mutationProbability = p; }
    void setMutationStdDev(float s) { mutationStdDev = s; }

private:
    ECS& ecs;
    Map& map;
    std::random_device rd;
    std::mt19937 rng;

    float mutationProbability;
    float mutationStdDev;
};