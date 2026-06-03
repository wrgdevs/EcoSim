#pragma once
#include "Entity.h"
#include "Components.h"

#include <vector>
#include <unordered_set>
#include <cassert>

// Lightweight ECS-ish storage for Phase 2.
// Note: Not a full generic ECS. Keeps per-component arrays indexed by Entity id.

class ECS {
public:
    ECS() = default;

    // create an entity (returns id)
    Entity createEntity() {
        Entity id = nextId++;
        alive.insert(id);
        ensureCapacity(id);
        return id;
    }

    void destroyEntity(Entity e) {
        if (alive.erase(e) == 0) return;
        // reset components to defaults if they exist
        if (e < positions.size()) positions[e] = Position{};
        if (e < velocities.size()) velocities[e] = Velocity{};
        if (e < energies.size()) energies[e] = Energy{};
        if (e < states.size()) states[e] = State{};
        if (e < ages.size()) ages[e] = Age{};
        if (e < species.size()) species[e] = SpeciesType::None;
        if (e < foods.size()) foods[e] = Food{};
        if (e < traits.size()) traits[e] = Traits{};
        if (e < reproductions.size()) reproductions[e] = Reproduction{};
    }

    bool isAlive(Entity e) const { return alive.find(e) != alive.end(); }

    // component adders
    void addPosition(Entity e, Position p) { ensureCapacity(e); positions[e] = p; }
    void addVelocity(Entity e, Velocity v) { ensureCapacity(e); velocities[e] = v; }
    void addEnergy(Entity e, Energy en) { ensureCapacity(e); energies[e] = en; }
    void addState(Entity e, State s) { ensureCapacity(e); states[e] = s; }
    void addAge(Entity e, Age a) { ensureCapacity(e); ages[e] = a; }
    void addSpecies(Entity e, SpeciesType sp) { ensureCapacity(e); species[e] = sp; }
    void addFood(Entity e, Food f) { ensureCapacity(e); foods[e] = f; }
    void addTraits(Entity e, Traits t) { ensureCapacity(e); traits[e] = t; }
    void addReproduction(Entity e, Reproduction r) { ensureCapacity(e); reproductions[e] = r; }

    // component getters (assume entity valid)
    Position& getPosition(Entity e) { assert(e < positions.size()); return positions[e]; }
    Velocity& getVelocity(Entity e) { assert(e < velocities.size()); return velocities[e]; }
    Energy& getEnergy(Entity e) { assert(e < energies.size()); return energies[e]; }
    State& getState(Entity e) { assert(e < states.size()); return states[e]; }
    Age& getAge(Entity e) { assert(e < ages.size()); return ages[e]; }
    SpeciesType& getSpecies(Entity e) { assert(e < species.size()); return species[e]; }
    Food& getFood(Entity e) { assert(e < foods.size()); return foods[e]; }
    Traits& getTraits(Entity e) { assert(e < traits.size()); return traits[e]; }
    Reproduction& getReproduction(Entity e) { assert(e < reproductions.size()); return reproductions[e]; }

    const std::unordered_set<Entity>& allEntities() const { return alive; }

private:
    void ensureCapacity(Entity e) {
        size_t need = static_cast<size_t>(e) + 1;
        if (positions.size() < need) positions.resize(need);
        if (velocities.size() < need) velocities.resize(need);
        if (energies.size() < need) energies.resize(need);
        if (states.size() < need) states.resize(need);
        if (ages.size() < need) ages.resize(need);
        if (species.size() < need) species.resize(need, SpeciesType::None);
        if (foods.size() < need) foods.resize(need);
        if (traits.size() < need) traits.resize(need);
        if (reproductions.size() < need) reproductions.resize(need);
    }

    Entity nextId{ 0 };
    std::unordered_set<Entity> alive;

    // component arrays (SoA-ish)
    std::vector<Position> positions;
    std::vector<Velocity> velocities;
    std::vector<Energy> energies;
    std::vector<State> states;
    std::vector<Age> ages;

    // Phase 2 additions
    std::vector<SpeciesType> species;
    std::vector<Food> foods;
    std::vector<Traits> traits;
    std::vector<Reproduction> reproductions;
};