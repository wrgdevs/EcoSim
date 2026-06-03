#pragma once
#include <SDL.h>
#include <SDL_ttf.h>
#include <string>
#include <vector>
#include <tuple>
#include "ECS.h"
#include "Map.h"
#include "SpatialHash.h"

struct SimControls {
    bool paused = false;
    bool singleStep = false;
    float mutationProbability = 0.2f;
    float mutationStdDev = 0.03f;
    bool requestSave = false;
    bool requestLoad = false;

    bool showHeatmap = false;
    bool showDensity = false;
    bool showLegend = true;
    bool showTrails = true;
    bool showGrid = true;
    bool showVision = false;
    bool showMiniMap = true;
    bool showEnergyBars = true;
    bool showStateLabels = false;
    bool showTraitGlow = true;
    bool showBalancePanel = true;
    bool cinematicMode = false;
    bool showTerrain = true;

    int presetRequest = 0; // 1 balanced, 2 herbivore bloom, 3 predator pressure, 4 evolution sandbox, 5 winter crash
    std::string seasonName = "Spring";
    float seasonPlantMultiplier = 1.0f;
    int generation = 0;
    std::vector<std::string> eventLog;

    int mouseX = 0;
    int mouseY = 0;
    bool mouseInside = false;

    float timeScale = 1.0f;
};

class RendererSDL {
public:
    RendererSDL(ECS& ecs, Map& map, int windowW = 1280, int windowH = 720);
    ~RendererSDL();

    bool init(const std::string& fontPath = "C:/Windows/Fonts/arial.ttf", int fontSize = 14);
    bool pollEvents(SimControls& controls);
    void render(const SimControls& controls, const SpatialHash* grid = nullptr);
    void render(const SpatialHash* grid = nullptr);

    bool saveState(const std::string& filename);
    bool loadState(const std::string& filename);

private:
    struct PopulationStats {
        int total = 0;
        int plants = 0;
        int prey = 0;
        int predators = 0;
        double avgEnergy = 0.0;
        double avgSpeed = 0.0;
        double avgVision = 0.0;
        double avgMetabolism = 0.0;
    };

    void worldToPixel(float wx, float wy, int& px, int& py) const;
    void pixelToWorld(int px, int py, float& wx, float& wy) const;
    void fillRect(int x, int y, int w, int h, SDL_Color col);
    void drawLine(int x1, int y1, int x2, int y2, SDL_Color col);
    void drawCircle(int cx, int cy, int radius, SDL_Color col, bool filled = true);
    void drawPanel(int x, int y, int w, int h, SDL_Color col);

    SDL_Color energyColor(float energy) const;
    SDL_Color speciesColor(SpeciesType sp, float energy) const;
    const char* speciesName(SpeciesType sp) const;
    const char* stateName(AIState st) const;
    PopulationStats collectStats() const;

    bool createTextTexture(const std::string& text, SDL_Color color, SDL_Texture*& outTex, int& outW, int& outH);
    void drawTextAt(int x, int y, const std::string& text, SDL_Color color);
    void drawTextLines(int x, int y, const std::vector<std::string>& lines, SDL_Color color, int lineGap = 4);

    void drawTerrainBackground(bool showGrid);
    void drawWorldFrame();
    void drawHUD(double fps, double frameMs, const SimControls& controls, const PopulationStats& stats);
    void drawLegend(const SimControls& controls);
    void drawMouseInfo(const SimControls& controls);
    void drawSelectedPanel();
    void drawMiniChart(const PopulationStats& stats);
    void drawMiniMap();
    void drawBalancePanel(const PopulationStats& stats);

    void drawEnergyHeatmap();
    void drawDensityOverlay(const SpatialHash* grid);
    void drawTrails();
    void drawAgents(const SimControls& controls);
    void spawnAt(SpeciesType sp, float wx, float wy, int count);

    Entity pickNearestEntity(float wx, float wy, float maxDist = 1.5f, const SpatialHash* grid = nullptr) const;
    void clampCamera();

    ECS& ecs;
    Map& map;

    int winW;
    int winH;

    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    TTF_Font* font = nullptr;
    bool ttfAvailable = false;

    std::vector<float> heatEnergySum;
    std::vector<int> heatCount;

    std::vector<std::tuple<Entity, int, int, Uint8>> trails;
    size_t maxTrailLen = 7000;

    std::vector<int> historyPlants;
    std::vector<int> historyPrey;
    std::vector<int> historyPredators;
    int historyFrameSkip = 0;

    float camX = 0.0f;
    float camY = 0.0f;
    float camScale = 1.0f;
    bool followSelected = false;

    Entity selected = INVALID_ENTITY;
    std::vector<SDL_Texture*> tmpTexturesToDestroy;
};
