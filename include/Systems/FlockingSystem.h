#pragma once
#include "../ECS.h"
#include "../Map.h"
#include "../SpatialHash.h"
#include "../MathUtils.h"
#include <random>

// FlockingSystem implements boid-like rules for group behavior (prey by default).
// It exposes a per-entity processEntity so it can run in parallel like other systems.
class FlockingSystem {
public:
    // weights: influence of each rule, neighborRadius in world units, desiredSeparation in world units
    FlockingSystem(ECS& ecs, Map& map,
        float separationWeight = 1.5f,
        float alignmentWeight = 1.0f,
        float cohesionWeight = 1.0f,
        float neighborRadius = 6.0f,
        float desiredSeparation = 1.0f);

    // single-threaded wrapper (keeps compatibility)
    void update(const SpatialHash& grid);

    // per-entity worker for parallel execution
    void processEntity(Entity e, const SpatialHash& grid);

    // tuning setters
    void setSeparationWeight(float w) { separationWeight = w; }
    void setAlignmentWeight(float w) { alignmentWeight = w; }
    void setCohesionWeight(float w) { cohesionWeight = w; }
    void setNeighborRadius(float r) { neighborRadius = r; }
    void setDesiredSeparation(float d) { desiredSeparation = d; }

private:
    ECS& ecs;
    Map& map;
    float separationWeight;
    float alignmentWeight;
    float cohesionWeight;
    float neighborRadius;
    float desiredSeparation;

    std::random_device rd;
    std::mt19937 rng;
};