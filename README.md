# EcoSim — Evolutionary Ecosystem Simulator

EcoSim is a real-time 2D ecosystem simulation built in C++17 with SDL2. It models plants, prey, and predators inside a dynamic world with terrain, seasons, genetics, energy systems, reproduction, population analytics, and emergent predator-prey behavior.

## Screenshots

<p align="center">
  <img src="docs/eco1.png" alt="EcoSim ecosystem simulation showing plants, prey, and predators moving across a terrain map with on-screen stats, controls, minimap, population trend, and ecosystem balance panel in a busy but organized interface" width="31%">
  <img src="docs/eco2.png" alt="EcoSim ecosystem simulation showing plants, prey, and predators moving across a terrain map with on-screen stats, controls, minimap, population trend, and ecosystem balance panel in a busy but organized interface" width="31%">
  <img src="docs/eco3.png" alt="EcoSim ecosystem simulation showing plants, prey, and predators moving across a terrain map with on-screen stats, controls, minimap, population trend, and ecosystem balance panel in a busy but organized interface" width="31%">
</p>

## Features

### Ecosystem Simulation
- Real-time predator-prey-plant food chain
- Energy, hunger, metabolism, aging, death, and reproduction systems
- Plant regrowth and maturity system
- Anti-extinction recovery mechanics to prevent instant ecosystem collapse
- Carrying-cap controls to keep the simulation stable
- Predator hunting, prey fleeing, wandering, resting, and flocking behavior

### Evolution and Genetics
- Genetic traits for speed, vision, metabolism, reproduction, and energy efficiency
- Trait inheritance with mutation
- Generation tracking
- Evolution statistics exported to `evolution_stats.csv`
- Population-level analytics for observing adaptation over time

### Environment
- Terrain/habitat system with plains, forests, water, and mountains
- Terrain affects movement, visibility, food availability, and agent behavior
- Seasonal cycle with spring, summer, fall, and winter
- Seasonal changes affect plant growth and ecosystem pressure

### Visualization
- SDL2-based real-time rendering
- Dynamic camera with zoom and pan
- Minimap
- Population graphs
- Density and heatmap overlays
- Entity trails
- Vision radius visualization
- Energy bars
- AI state labels
- Trait glow rings
- Mouse-over entity inspection
- Interactive HUD and ecosystem balance panel

### Developer/Architecture
- C++17
- SDL2 and SDL2_ttf
- Custom ECS-style architecture
- Separated systems for AI, energy, movement, flocking, interaction, reproduction, rendering, and evolution
- Spatial hash acceleration for nearby-entity queries
- Multithreaded update support through a thread pool

## Controls

| Key / Mouse | Action |
|---|---|
| Mouse wheel | Zoom in/out |
| Mouse drag / camera controls | Pan camera |
| Hover entity | Show entity information |
| Space | Pause/resume simulation |
| N | Single-step simulation while paused |
| `+` / `-` | Adjust simulation speed |
| H | Toggle heatmap overlay |
| D | Toggle density overlay |
| T | Toggle trails |
| V | Toggle vision radius |
| G | Toggle grid |
| C | Toggle cinematic mode |
| M | Toggle minimap |
| E | Toggle energy bars |
| Z | Toggle AI labels |
| Q | Toggle trait glow rings |
| Y | Toggle ecosystem balance panel |
| P | Spawn plant near mouse |
| O | Spawn prey near mouse |
| I | Spawn predator near mouse |
| 1 | Balanced ecosystem preset |
| 2 | Prey-heavy preset |
| 3 | Predator-heavy preset |
| 4 | Evolution sandbox preset |
| 5 | Apocalypse/stress-test preset |

Some controls may depend on the current branch/version of the source files.

## Project Structure

```text
EcoSim/
├── EcoSim.cpp
├── EcoSim.vcxproj
├── EcoSim.vcxproj.filters
├── include/
│   ├── Components.h
│   ├── ECS.h
│   ├── Entity.h
│   ├── Map.h
│   ├── MathUtils.h
│   ├── RendererSDL.h
│   ├── SpatialHash.h
│   ├── ThreadPool.h
│   └── Systems/
│       ├── AISystem.h
│       ├── EnergySystem.h
│       ├── EvolutionSystem.h
│       ├── FlockingSystem.h
│       ├── InteractionSystem.h
│       ├── MovementSystem.h
│       ├── RenderingSystem.h
│       └── ReproductionSystem.h
├── src/
│   ├── AISystem.cpp
│   ├── EnergySystem.cpp
│   ├── EvolutionSystem.cpp
│   ├── FlockingSystem.cpp
│   ├── InteractionSystem.cpp
│   ├── MovementSystem.cpp
│   ├── RendererSDL.cpp
│   ├── RenderingSystem.cpp
│   ├── ReproductionSystem.cpp
│   └── ThreadPool.cpp
├── docs/
│   ├── eco1.png
│   ├── eco2.png
│   └── eco3.png
└── evolution_stats.csv
```

## Requirements

- C++17-compatible compiler
- SDL2
- SDL2_ttf

Typical required DLLs:

```text
SDL2.dll
SDL2_ttf.dll
```