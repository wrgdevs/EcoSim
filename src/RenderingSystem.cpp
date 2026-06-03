#include "../include/Systems/RenderingSystem.h"

RenderingSystem::RenderingSystem(ECS& ecs_, Map& map_) : ecs(ecs_), map(map_) {}

void RenderingSystem::render() {
    int w = map.getWidth();
    int h = map.getHeight();
    std::vector<std::string> grid(h, std::string(w, '.'));

    for (auto e : ecs.allEntities()) {
        if (!ecs.isAlive(e)) continue;
        auto pos = ecs.getPosition(e);
        int x = static_cast<int>(pos.x);
        int y = static_cast<int>(pos.y);
        if (x < 0 || y < 0 || x >= w || y >= h) continue;
        char ch = '?';
        auto sp = ecs.getSpecies(e);
        float energy = ecs.getEnergy(e).value;
        if (sp == SpeciesType::Plant) ch = '*';
        else if (sp == SpeciesType::Prey) ch = (energy > 60.0f) ? 'P' : 'p';
        else if (sp == SpeciesType::Predator) ch = (energy > 60.0f) ? 'X' : 'x';
        grid[y][x] = ch;
    }

    // clear screen (ANSI)
    std::cout << "\x1B[2J\x1B[H";
    for (auto& row : grid) std::cout << row << '\n';

    int total = 0;
    int plants = 0, preys = 0, preds = 0;
    float avgEnergy = 0.0f;
    for (auto e : ecs.allEntities()) {
        if (!ecs.isAlive(e)) continue;
        total++;
        auto sp = ecs.getSpecies(e);
        if (sp == SpeciesType::Plant) ++plants;
        else if (sp == SpeciesType::Prey) ++preys;
        else if (sp == SpeciesType::Predator) ++preds;
        avgEnergy += ecs.getEnergy(e).value;
    }
    if (total) avgEnergy /= total;
    std::cout << "Total: " << total << "  Plants: " << plants << "  Prey: " << preys << "  Pred: " << preds << "  AvgEnergy: " << std::fixed << std::setprecision(1) << avgEnergy << '\n';
    std::cout << "Controls: Ctrl+C to exit\n";
}