// main.cpp (Phase 6 - full)
#include "include/ECS.h"
#include "include/Map.h"

#include "include/Systems/MovementSystem.h"
#include "include/Systems/AISystem.h"
#include "include/Systems/EnergySystem.h"
#include "include/Systems/InteractionSystem.h"
#include "include/Systems/ReproductionSystem.h"
#include "include/Systems/RenderingSystem.h"
#include "include/Systems/EvolutionSystem.h"
#include "include/Systems/FlockingSystem.h"

#include "include/SpatialHash.h"
#include "include/ThreadPool.h"
#include "include/RendererSDL.h"

#include <iostream>
#include <thread>
#include <chrono>
#include <random>
#include <vector>
#include <future>
#include <algorithm>
#include <cmath>
#include <SDL_main.h>

int main(int argc, char* argv[]) {
    // --- Config ---
    const int mapW = 96;
    const int mapH = 36;
    const int initialPlants = 420;
    const int initialPrey = 95;
    const int initialPredators = 8;
    const int targetPlants = 520;
    const int softPreyFloor = 35;
    const int softPredatorFloor = 3;
    const int maxPlants = 950;
    const int maxPrey = 260;
    const int maxPredators = 45;
    const float timestep = 1.0f; // base simulation step; scaled by UI timeScale
    const int maxFrames = 20000;
    const float cellSize = 5.0f; // spatial hash cell size (tweak for perf/accuracy)

    // --- Setup ---
    ECS ecs;
    Map map(mapW, mapH);

    MovementSystem movement(ecs, map);
    AISystem ai(ecs, map);
    EnergySystem energySys(ecs);
    InteractionSystem interaction(ecs);
    ReproductionSystem reproduction(ecs, map, /*mutationProb=*/0.2f, /*mutationStdDev=*/0.03f);
    EvolutionSystem evolution(ecs, "evolution_stats.csv", 10);
    FlockingSystem flocking(ecs, map);

    SpatialHash grid(mapW, mapH, cellSize);

    // SDL renderer (visual + simple UI)
    RendererSDL renderer(ecs, map, 1280, 720);
    if (!renderer.init()) {
        std::cerr << "Renderer init failed. Exiting.\n";
        return -1;
    }

    SimControls controls;
    controls.mutationProbability = 0.2f;
    controls.mutationStdDev = 0.03f;

    int lastPlants = initialPlants, lastPrey = initialPrey, lastPredators = initialPredators;
    int lastMaxGeneration = 0;
    auto addEvent = [&](const std::string& msg) {
        controls.eventLog.push_back(msg);
        if (controls.eventLog.size() > 7) controls.eventLog.erase(controls.eventLog.begin());
        std::cout << "[event] " << msg << "\n";
    };

    // Random generator for entity creation
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<float> preySpeedDist(0.24f, 0.48f);
    std::uniform_real_distribution<float> predatorSpeedDist(0.28f, 0.55f);
    std::uniform_real_distribution<float> preyEnergyDist(95.0f, 150.0f);
    std::uniform_real_distribution<float> predatorEnergyDist(145.0f, 215.0f);
    std::uniform_real_distribution<float> preyVisionDist(5.0f, 9.0f);
    std::uniform_real_distribution<float> predatorVisionDist(7.0f, 12.0f);
    std::uniform_real_distribution<float> metabolismDist(0.65f, 1.15f);

    auto createPlant = [&](float x, float y, float maturity = 1.0f) {
        Entity p = ecs.createEntity();
        ecs.addPosition(p, Position{ x, y });
        ecs.addVelocity(p, Velocity{});
        ecs.addSpecies(p, SpeciesType::Plant);
        float habitat = map.plantGrowthMultiplier(map.terrainAt(x, y));
        float maxNutrition = (28.0f + static_cast<float>(gen() % 18)) * std::max(0.55f, habitat);
        ecs.addFood(p, Food{ maxNutrition * maturity, maxNutrition, (0.035f + static_cast<float>(gen() % 35) / 1000.0f) * habitat });
        ecs.addEnergy(p, Energy{ 0.0f });
        ecs.addState(p, State{ AIState::Idle });
        ecs.addAge(p, Age{ 0, 18000 + static_cast<int>(gen() % 9000) });
        return p;
    };

    auto createAnimal = [&](SpeciesType sp, float x, float y, float energyBoost = 0.0f) {
        Entity e = ecs.createEntity();
        ecs.addPosition(e, Position{ x, y });
        Traits t;
        if (sp == SpeciesType::Predator) {
            t.speed = predatorSpeedDist(gen);
            t.vision = predatorVisionDist(gen);
            t.metabolism = metabolismDist(gen) * 1.08f;
            t.reproductionThreshold = 215.0f;
            auto vel = map.randomVelocity(t.speed * 0.55f);
            ecs.addVelocity(e, Velocity{ vel.first, vel.second });
            ecs.addEnergy(e, Energy{ predatorEnergyDist(gen) + energyBoost });
            ecs.addAge(e, Age{ 0, 5200 });
            ecs.addReproduction(e, Reproduction{ 80, 240 });
            ecs.addState(e, State{ AIState::Hunting });
        } else {
            t.speed = preySpeedDist(gen);
            t.vision = preyVisionDist(gen);
            t.metabolism = metabolismDist(gen);
            t.reproductionThreshold = 145.0f;
            auto vel = map.randomVelocity(t.speed * 0.55f);
            ecs.addVelocity(e, Velocity{ vel.first, vel.second });
            ecs.addEnergy(e, Energy{ preyEnergyDist(gen) + energyBoost });
            ecs.addAge(e, Age{ 0, 4200 });
            ecs.addReproduction(e, Reproduction{ 30, 120 });
            ecs.addState(e, State{ AIState::Searching });
        }
        ecs.addSpecies(e, sp);
        ecs.addTraits(e, t);
        return e;
    };

    // Spawn initial plants, with mixed maturity so the map starts alive.
    for (int i = 0; i < initialPlants; ++i) {
        auto pos = map.randomPlantPos();
        createPlant(pos.first, pos.second, 0.55f + static_cast<float>(gen() % 45) / 100.0f);
    }

    // Spawn initial prey
    for (int i = 0; i < initialPrey; ++i) {
        auto pos = map.randomLandPos();
        createAnimal(SpeciesType::Prey, pos.first, pos.second);
    }

    // Spawn initial predators
    for (int i = 0; i < initialPredators; ++i) {
        auto pos = map.randomLandPos();
        createAnimal(SpeciesType::Predator, pos.first, pos.second);
    }

    // --- Thread pool setup ---
    unsigned int hw = std::thread::hardware_concurrency();
    size_t numThreads = (hw > 1) ? static_cast<size_t>(hw - 1) : 1; // keep one core for main/render
    ThreadPool pool(numThreads);

    // --- Main loop (parallelized) ---
    for (int frame = 0; frame < maxFrames; ++frame) {
        // handle SDL events and update controls (pause, save/load, param tweaks)
        if (!renderer.pollEvents(controls)) break;

        // apply parameter changes from controls to systems
        reproduction.setMutationProbability(controls.mutationProbability);
        reproduction.setMutationStdDev(controls.mutationStdDev);

        // If a save or load was requested, perform it synchronously on main thread
        if (controls.requestSave) {
            renderer.saveState("ecosim_save.txt");
            controls.requestSave = false;
        }
        if (controls.requestLoad) {
            renderer.loadState("ecosim_save.txt");
            controls.requestLoad = false;
        }

        if (controls.presetRequest != 0) {
            int preset = controls.presetRequest;
            controls.presetRequest = 0;
            std::vector<Entity> wipe;
            for (auto e : ecs.allEntities()) if (ecs.isAlive(e)) wipe.push_back(e);
            for (auto e : wipe) ecs.destroyEntity(e);
            map.generateTerrain(static_cast<unsigned>(1000 + preset));
            int pPlants = 520, pPrey = 95, pPred = 8;
            if (preset == 2) { pPlants = 760; pPrey = 170; pPred = 2; addEvent("Preset: herbivore bloom"); }
            else if (preset == 3) { pPlants = 560; pPrey = 145; pPred = 20; addEvent("Preset: predator pressure"); }
            else if (preset == 4) { pPlants = 650; pPrey = 130; pPred = 10; controls.mutationProbability = 0.45f; controls.mutationStdDev = 0.055f; addEvent("Preset: evolution sandbox"); }
            else if (preset == 5) { pPlants = 180; pPrey = 80; pPred = 7; addEvent("Preset: winter crash recovery"); }
            else { addEvent("Preset: balanced ecosystem"); }
            for (int i = 0; i < pPlants; ++i) { auto pos = map.randomPlantPos(); createPlant(pos.first, pos.second, 0.45f + static_cast<float>(gen() % 55) / 100.0f); }
            for (int i = 0; i < pPrey; ++i) { auto pos = map.randomLandPos(); createAnimal(SpeciesType::Prey, pos.first, pos.second, preset == 5 ? 20.0f : 0.0f); }
            for (int i = 0; i < pPred; ++i) { auto pos = map.randomLandPos(); createAnimal(SpeciesType::Predator, pos.first, pos.second, 0.0f); }
            lastPlants = pPlants; lastPrey = pPrey; lastPredators = pPred;
        }

        if (controls.paused && !controls.singleStep) {
            // still update and render UI but skip simulation steps
            grid.build(ecs);
            renderer.render(controls, &grid);
            std::this_thread::sleep_for(std::chrono::milliseconds(16));
            continue;
        }

        const float scaledTimestep = timestep * controls.timeScale;
        const int seasonLength = 1800;
        const int seasonIndex = (frame / seasonLength) % 4;
        const char* seasonNames[] = { "Spring", "Summer", "Fall", "Winter" };
        const float seasonGrowth[] = { 1.75f, 1.10f, 0.72f, 0.28f };
        controls.seasonName = seasonNames[seasonIndex];
        controls.seasonPlantMultiplier = seasonGrowth[seasonIndex];

        // 1) Build spatial grid from current positions
        grid.build(ecs);

        // 2) Collect current live entities into a vector for indexed partitioning
        std::vector<Entity> live;
        live.reserve(ecs.allEntities().size());
        for (auto e : ecs.allEntities()) if (ecs.isAlive(e)) live.push_back(e);
        size_t n = live.size();
        if (n == 0) {
            for (int i = 0; i < initialPlants; ++i) { auto pos = map.randomPlantPos(); createPlant(pos.first, pos.second, 0.8f); }
            for (int i = 0; i < initialPrey; ++i) { auto pos = map.randomLandPos(); createAnimal(SpeciesType::Prey, pos.first, pos.second, 30.0f); }
            for (int i = 0; i < initialPredators; ++i) { auto pos = map.randomLandPos(); createAnimal(SpeciesType::Predator, pos.first, pos.second, 30.0f); }
            continue;
        }

        // Helper: schedule tasks in roughly numThreads chunks
        auto schedule_for_entities = [&](auto workerFn) {
            std::vector<std::future<void>> futures;
            const size_t chunk = std::max<size_t>(1, (n + numThreads - 1) / numThreads);
            for (size_t t = 0; t < numThreads; ++t) {
                size_t start = t * chunk;
                if (start >= n) break;
                size_t end = std::min(n, start + chunk);
                futures.push_back(pool.enqueue([start, end, &live, &workerFn]() {
                    for (size_t i = start; i < end; ++i) workerFn(live[i]);
                    }));
            }
            for (auto& f : futures) f.get();
            };

        // 3) AI update (parallel)
        {
            AISystem& s = ai;
            schedule_for_entities([&](Entity e) {
                s.processEntity(e, scaledTimestep, grid);
                });
        }

        // 4) Flocking update (parallel) - runs after AI and before Movement
        {
            FlockingSystem& s = flocking;
            schedule_for_entities([&](Entity e) {
                s.processEntity(e, grid);
                });
        }

        // 5) Movement update (parallel)
        {
            MovementSystem& s = movement;
            schedule_for_entities([&](Entity e) {
                s.processEntity(e, scaledTimestep);
                });
        }

        // 6) Energy update (parallel) -> collects toRemoveEnergy
        std::vector<Entity> toRemoveAll;
        {
            std::vector<std::vector<Entity>> perThreadRemovals(numThreads);
            const size_t chunk = std::max<size_t>(1, (n + numThreads - 1) / numThreads);
            std::vector<std::future<void>> futures;
            for (size_t t = 0; t < numThreads; ++t) {
                size_t start = t * chunk;
                if (start >= n) break;
                size_t end = std::min(n, start + chunk);
                futures.push_back(pool.enqueue([start, end, &live, &perThreadRemovals, t, &energySys, scaledTimestep]() {
                    for (size_t i = start; i < end; ++i) energySys.processEntity(live[i], scaledTimestep, perThreadRemovals[t]);
                    }));
            }
            for (auto& f : futures) f.get();
            // merge
            for (auto& vec : perThreadRemovals) {
                toRemoveAll.insert(toRemoveAll.end(), vec.begin(), vec.end());
            }
        }

        // 7) Interaction update (parallel) -> collects toRemoveInteract
        {
            std::vector<std::vector<Entity>> perThreadRemovals(numThreads);
            const size_t chunk = std::max<size_t>(1, (n + numThreads - 1) / numThreads);
            std::vector<std::future<void>> futures;
            for (size_t t = 0; t < numThreads; ++t) {
                size_t start = t * chunk;
                if (start >= n) break;
                size_t end = std::min(n, start + chunk);
                futures.push_back(pool.enqueue([start, end, &live, &perThreadRemovals, t, &interaction, &grid]() {
                    for (size_t i = start; i < end; ++i) interaction.processEntity(live[i], perThreadRemovals[t], grid);
                    }));
            }
            for (auto& f : futures) f.get();
            for (auto& vec : perThreadRemovals) {
                toRemoveAll.insert(toRemoveAll.end(), vec.begin(), vec.end());
            }
        }

        // 8) Remove dead/eaten entities (main thread) - dedupe removals
        if (!toRemoveAll.empty()) {
            std::sort(toRemoveAll.begin(), toRemoveAll.end());
            toRemoveAll.erase(std::unique(toRemoveAll.begin(), toRemoveAll.end()), toRemoveAll.end());
            for (auto e : toRemoveAll) ecs.destroyEntity(e);
        }

        // 9) Reproduction (parallel) -> collect spawn requests then apply on main thread
        std::vector<SpawnRequest> allSpawns;
        {
            std::vector<std::vector<SpawnRequest>> perThreadSpawns(numThreads);
            const size_t chunk = std::max<size_t>(1, (n + numThreads - 1) / numThreads);
            std::vector<std::future<void>> futures;
            for (size_t t = 0; t < numThreads; ++t) {
                size_t start = t * chunk;
                if (start >= n) break;
                size_t end = std::min(n, start + chunk);
                futures.push_back(pool.enqueue([start, end, &live, &perThreadSpawns, t, frame, &reproduction]() {
                    for (size_t i = start; i < end; ++i) reproduction.processEntity(live[i], frame, perThreadSpawns[t]);
                    }));
            }
            for (auto& f : futures) f.get();
            for (auto& vec : perThreadSpawns) {
                allSpawns.insert(allSpawns.end(), vec.begin(), vec.end());
            }
        }

        // Instantiate spawned entities on main thread
        std::vector<Entity> spawned;
        for (auto& r : allSpawns) {
            Entity child = ecs.createEntity();
            ecs.addPosition(child, r.pos);
            ecs.addVelocity(child, r.vel);
            ecs.addEnergy(child, r.energy);
            ecs.addSpecies(child, r.species);
            ecs.addTraits(child, r.traits);
            ecs.addState(child, State{ AIState::Idle });
            if (r.species == SpeciesType::Predator) {
                ecs.addAge(child, Age{ 0, 5200 });
                ecs.addReproduction(child, Reproduction{ 160, 240 });
            } else {
                ecs.addAge(child, Age{ 0, 4200 });
                ecs.addReproduction(child, Reproduction{ 80, 120 });
            }
            spawned.push_back(child);
        }

        // 10) Ecology manager: regrowth, carrying caps, and soft anti-extinction.
        // This keeps the sim interesting for minutes, while still allowing boom/bust cycles.
        if (frame % 6 == 0) {
            int plantCount = 0, preyCount = 0, predatorCount = 0;
            for (auto e : ecs.allEntities()) {
                if (!ecs.isAlive(e)) continue;
                SpeciesType sp = ecs.getSpecies(e);
                if (sp == SpeciesType::Plant) ++plantCount;
                else if (sp == SpeciesType::Prey) ++preyCount;
                else if (sp == SpeciesType::Predator) ++predatorCount;
            }

            int maxGenerationSeen = 0;
            for (auto e : ecs.allEntities()) {
                if (!ecs.isAlive(e)) continue;
                SpeciesType sp = ecs.getSpecies(e);
                if (sp != SpeciesType::Plant) maxGenerationSeen = std::max(maxGenerationSeen, ecs.getTraits(e).generation);
            }
            controls.generation = maxGenerationSeen;
            if (frame % 120 == 0) {
                if (preyCount > lastPrey * 1.35 && preyCount > 70) addEvent("Prey population boom");
                if (predatorCount > lastPredators * 1.45 && predatorCount > 6) addEvent("Predator boom detected");
                if (plantCount < lastPlants * 0.55 && lastPlants > 150) addEvent("Vegetation crash");
                if (preyCount < 12 && lastPrey >= 12) addEvent("Prey near-extinction warning");
                if (predatorCount == 0 && lastPredators > 0) addEvent("Predators extinct");
                if (maxGenerationSeen > lastMaxGeneration) addEvent("New generation " + std::to_string(maxGenerationSeen) + " emerged");
                lastPlants = plantCount; lastPrey = preyCount; lastPredators = predatorCount; lastMaxGeneration = maxGenerationSeen;
            }

            float seasonalBoost = controls.seasonPlantMultiplier;
            int plantBudget = std::min(28, std::max(1, static_cast<int>((targetPlants - plantCount) * 0.045f * seasonalBoost)));
            if (plantCount < targetPlants && plantCount < maxPlants) {
                for (int k = 0; k < plantBudget; ++k) {
                    auto pos = map.randomPlantPos();
                    createPlant(pos.first, pos.second, 0.25f);
                }
            }

            // Prey immigration: tiny trickle when prey almost die out.
            if (preyCount > 0 && preyCount < softPreyFloor && plantCount > 120 && frame % 60 == 0) {
                for (int k = 0; k < 4; ++k) { auto pos = map.randomLandPos(); createAnimal(SpeciesType::Prey, pos.first, pos.second, 45.0f); }
            }

            // Predator reintroduction is slower and requires enough prey.
            if (predatorCount > 0 && predatorCount < softPredatorFloor && preyCount > 90 && frame % 240 == 0) {
                auto pos = map.randomLandPos();
                createAnimal(SpeciesType::Predator, pos.first, pos.second, 35.0f);
            }

            // Carrying capacity pressure: remove the oldest/weakest-looking excess to
            // prevent runaway entity counts from tanking FPS.
            if (plantCount > maxPlants || preyCount > maxPrey || predatorCount > maxPredators) {
                std::vector<Entity> excess;
                for (auto e : ecs.allEntities()) {
                    if (!ecs.isAlive(e)) continue;
                    SpeciesType sp = ecs.getSpecies(e);
                    if ((sp == SpeciesType::Plant && plantCount > maxPlants) ||
                        (sp == SpeciesType::Prey && preyCount > maxPrey) ||
                        (sp == SpeciesType::Predator && predatorCount > maxPredators)) {
                        excess.push_back(e);
                    }
                }
                std::sort(excess.begin(), excess.end(), [&](Entity a, Entity b) {
                    return ecs.getEnergy(a).value < ecs.getEnergy(b).value;
                });
                int removals = std::min<int>(12, static_cast<int>(excess.size()));
                for (int i = 0; i < removals; ++i) ecs.destroyEntity(excess[i]);
            }
        }

        // 11) Evolution sampling (writes CSV every interval)
        evolution.update(frame);

        // 12) render (single-threaded visual)
        renderer.render(controls, &grid);
        controls.singleStep = false;

        // short sleep keeps the SDL window responsive; use +/- for simulation speed
        std::this_thread::sleep_for(std::chrono::milliseconds(16));
    }

    std::cout << "Simulation finished\n";
    return 0;
}