#pragma once
#include <cstdint>

// Position component
struct Position {
    float x = 0.0f;
    float y = 0.0f;
};

// Velocity component
struct Velocity {
    float vx = 0.0f;
    float vy = 0.0f;
};

// Energy / hunger
struct Energy {
    float value = 100.0f;
};

// Simple AI state enumeration
enum class AIState : uint8_t {
    Idle = 0,
    Searching,
    Hunting,
    Fleeing,
    Eating,
    Reproducing,
    Resting,
    Wandering
};

// Agent state component
struct State {
    AIState state = AIState::Idle;
};

// Age component
struct Age {
    int age = 0;
    int lifespan = 1000; // frames by default
};

// Species type
enum class SpeciesType : uint8_t {
    None = 0,
    Plant,
    Prey,
    Predator
};

// Food / plant component
struct Food {
    float nutrition = 25.0f;      // energy gained when eaten
    float maxNutrition = 35.0f;   // mature plant nutrition cap
    float growthRate = 0.05f;     // nutrition gained per simulated second
};

// Simple genetic traits stored per agent
struct Traits {
    float speed = 0.35f;                // movement speed
    float vision = 6.0f;                // proximity search radius
    float metabolism = 1.0f;            // energy consumption multiplier
    float reproductionThreshold = 140.0f; // energy required to reproduce
    int generation = 0;                  // inherited generation counter for evolution display
};

// Reproduction metadata (cooldown frames)
struct Reproduction {
    int cooldown = 0;
    int cooldownMax = 30; // frames between reproduction events
};