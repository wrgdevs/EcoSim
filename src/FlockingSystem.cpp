#include "../include/Systems/FlockingSystem.h"
#include <cmath>
#include <vector>
#include <algorithm>

// helper: limit vector magnitude to max
static inline void limitVec(float& x, float& y, float maxLen) {
    float lenSq = x * x + y * y;
    if (lenSq > maxLen * maxLen) {
        float len = std::sqrt(lenSq);
        x = x / len * maxLen;
        y = y / len * maxLen;
    }
}

// helper: add scaled vector
static inline void addScaled(float& x, float& y, float sx, float sy, float scale) {
    x += sx * scale;
    y += sy * scale;
}

FlockingSystem::FlockingSystem(ECS& ecs_, Map& map_,
    float separationWeight_, float alignmentWeight_, float cohesionWeight_,
    float neighborRadius_, float desiredSeparation_)
    : ecs(ecs_), map(map_),
    separationWeight(separationWeight_),
    alignmentWeight(alignmentWeight_),
    cohesionWeight(cohesionWeight_),
    neighborRadius(neighborRadius_),
    desiredSeparation(desiredSeparation_),
    rng(rd())
{}

void FlockingSystem::update(const SpatialHash& grid) {
    for (auto e : ecs.allEntities()) {
        if (!ecs.isAlive(e)) continue;
        processEntity(e, grid);
    }
}

void FlockingSystem::processEntity(Entity e, const SpatialHash& grid) {
    if (!ecs.isAlive(e)) return;

    // Only apply flocking to Prey (change if you want predators or other species to flock)
    if (ecs.getSpecies(e) != SpeciesType::Prey) return;

    auto& pos = ecs.getPosition(e);
    auto& vel = ecs.getVelocity(e);
    auto& traits = ecs.getTraits(e);

    // neighbors from spatial hash
    auto candidates = grid.queryRadius(pos.x, pos.y, neighborRadius);

    // accumulators
    float sepX = 0.0f, sepY = 0.0f;           // separation vector
    float alignX = 0.0f, alignY = 0.0f;       // alignment (avg velocity)
    float cohX = 0.0f, cohY = 0.0f;           // cohesion (avg position)
    int count = 0;
    int sepCount = 0;

    float neighborRadiusSq = neighborRadius * neighborRadius;
    float desiredSepSq = desiredSeparation * desiredSeparation;

    for (auto cand : candidates) {
        if (cand == e) continue;
        if (!ecs.isAlive(cand)) continue;
        if (ecs.getSpecies(cand) != SpeciesType::Prey) continue;

        auto& cpos = ecs.getPosition(cand);
        float dx = cpos.x - pos.x;
        float dy = cpos.y - pos.y;
        float d2 = dx * dx + dy * dy;
        if (d2 > neighborRadiusSq) continue;

        // cohesion: sum positions
        cohX += cpos.x;
        cohY += cpos.y;

        // alignment: sum velocities
        auto& cvel = ecs.getVelocity(cand);
        alignX += cvel.vx;
        alignY += cvel.vy;

        ++count;

        // separation: if too close, steer away proportionally
        if (d2 < desiredSepSq && d2 > 1e-6f) {
            // vector pointing away from neighbor (inverse of direction)
            float invDist = 1.0f / std::sqrt(d2);
            sepX += (pos.x - cpos.x) * invDist; // normalized away vector
            sepY += (pos.y - cpos.y) * invDist;
            ++sepCount;
        }
    }

    // build steering components
    float steerX = 0.0f, steerY = 0.0f;

    // Separation
    if (sepCount > 0) {
        sepX /= static_cast<float>(sepCount);
        sepY /= static_cast<float>(sepCount);
        // weigh separation
        addScaled(steerX, steerY, sepX, sepY, separationWeight);
    }

    // Alignment
    if (count > 0) {
        alignX /= static_cast<float>(count);
        alignY /= static_cast<float>(count);
        // want to match average velocity: desired = avgVel - currentVel
        float desiredX = alignX;
        float desiredY = alignY;
        float diffX = desiredX - vel.vx;
        float diffY = desiredY - vel.vy;
        addScaled(steerX, steerY, diffX, diffY, alignmentWeight);
    }

    // Cohesion
    if (count > 0) {
        cohX /= static_cast<float>(count);
        cohY /= static_cast<float>(count);
        // desired = vector toward center
        float dirX = cohX - pos.x;
        float dirY = cohY - pos.y;
        auto norm = normalize(dirX, dirY);
        addScaled(steerX, steerY, norm.first, norm.second, cohesionWeight);
    }

    // Apply steering to velocity, then clamp to max speed (traits.speed)
    vel.vx += steerX;
    vel.vy += steerY;

    // Limit speed to traits.speed (but don't set negative)
    float maxSpeed = std::max(0.01f, traits.speed);
    limitVec(vel.vx, vel.vy, maxSpeed);

    // Optional: apply small damping to prevent runaway oscillations
    const float damping = 0.98f;
    vel.vx *= damping;
    vel.vy *= damping;
}