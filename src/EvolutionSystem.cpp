#include "../include/Systems/EvolutionSystem.h"
#include "../include/MathUtils.h"
#include <vector>
#include <string>

EvolutionSystem::EvolutionSystem(ECS& ecs_, const std::string& csvPath, int sampleInterval)
    : ecs(ecs_), interval(sampleInterval)
{
    out.open(csvPath, std::ios::out);
    if (out.is_open()) {
        out << "frame,species,count,avgEnergy,avgSpeed,avgVision,avgMetabolism,avgReproductionThreshold\n";
        out.flush();
    }
}

EvolutionSystem::~EvolutionSystem() {
    if (out.is_open()) out.close();
}

void EvolutionSystem::update(int frame) {
    if ((frame % interval) == 0) sampleAndWrite(frame);
}

void EvolutionSystem::sampleAndWrite(int frame) {
    // We'll compute statistics for Plant, Prey, Predator
    struct Acc {
        int count = 0;
        double sumEnergy = 0.0;
        double sumSpeed = 0.0;
        double sumVision = 0.0;
        double sumMet = 0.0;
        double sumRepro = 0.0;
    };

    Acc plantAcc, preyAcc, predAcc;

    for (auto e : ecs.allEntities()) {
        if (!ecs.isAlive(e)) continue;
        SpeciesType sp = ecs.getSpecies(e);
        double energy = ecs.getEnergy(e).value;
        if (sp == SpeciesType::Plant) {
            plantAcc.count++;
            plantAcc.sumEnergy += energy;
            // plants don't have Traits in our model; leave trait sums zero
        }
        else if (sp == SpeciesType::Prey) {
            preyAcc.count++;
            preyAcc.sumEnergy += energy;
            Traits& t = ecs.getTraits(e);
            preyAcc.sumSpeed += t.speed;
            preyAcc.sumVision += t.vision;
            preyAcc.sumMet += t.metabolism;
            preyAcc.sumRepro += t.reproductionThreshold;
        }
        else if (sp == SpeciesType::Predator) {
            predAcc.count++;
            predAcc.sumEnergy += energy;
            Traits& t = ecs.getTraits(e);
            predAcc.sumSpeed += t.speed;
            predAcc.sumVision += t.vision;
            predAcc.sumMet += t.metabolism;
            predAcc.sumRepro += t.reproductionThreshold;
        }
    }

    auto writeRow = [&](const std::string& speciesName, const Acc& a) {
        double avgEnergy = (a.count > 0) ? (a.sumEnergy / a.count) : 0.0;
        double avgSpeed = (a.count > 0) ? (a.sumSpeed / a.count) : 0.0;
        double avgVision = (a.count > 0) ? (a.sumVision / a.count) : 0.0;
        double avgMet = (a.count > 0) ? (a.sumMet / a.count) : 0.0;
        double avgRepro = (a.count > 0) ? (a.sumRepro / a.count) : 0.0;

        if (out.is_open()) {
            out << frame << "," << speciesName << "," << a.count << ",";
            out << std::fixed << std::setprecision(3)
                << avgEnergy << "," << avgSpeed << "," << avgVision << "," << avgMet << "," << avgRepro << "\n";
        }
        };

    writeRow("Plant", plantAcc);
    writeRow("Prey", preyAcc);
    writeRow("Predator", predAcc);

    if (out.good()) out.flush();
}