#pragma once
#include "../ECS.h"
#include <string>
#include <fstream>
#include <iomanip>

// EvolutionSystem samples population statistics and writes a CSV for plotting.
// Columns: frame, species, count, avgEnergy, avgSpeed, avgVision, avgMetabolism, avgReproductionThreshold
class EvolutionSystem {
public:
    EvolutionSystem(ECS& ecs, const std::string& csvPath = "evolution_stats.csv", int sampleInterval = 10);

    // called each frame; will append a row every sampleInterval frames
    void update(int frame);

    // flush and close file (called automatically on destruction)
    ~EvolutionSystem();

private:
    void sampleAndWrite(int frame);
    ECS& ecs;
    std::ofstream out;
    int interval;
};