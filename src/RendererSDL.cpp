#include "../include/RendererSDL.h"

#include <iostream>
#include <fstream>
#include <cmath>
#include <algorithm>
#include <sstream>
#include <iomanip>
#include <random>

RendererSDL::RendererSDL(ECS& ecs_, Map& map_, int windowW, int windowH)
    : ecs(ecs_), map(map_), winW(windowW), winH(windowH) {
    heatEnergySum.resize(map.getWidth() * map.getHeight(), 0.0f);
    heatCount.resize(map.getWidth() * map.getHeight(), 0);
    camScale = static_cast<float>(winH) / static_cast<float>(map.getHeight());
}

RendererSDL::~RendererSDL() {
    for (auto t : tmpTexturesToDestroy) if (t) SDL_DestroyTexture(t);
    if (font) TTF_CloseFont(font);
    if (renderer) SDL_DestroyRenderer(renderer);
    if (window) SDL_DestroyWindow(window);
    if (ttfAvailable) TTF_Quit();
    SDL_Quit();
}

bool RendererSDL::init(const std::string& fontPath, int fontSize) {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0) {
        std::cerr << "SDL_Init Error: " << SDL_GetError() << "\n";
        return false;
    }
    window = SDL_CreateWindow("EcoSim - Ecosystem Visual Debugger", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                              winW, winH, SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
    if (!window) {
        std::cerr << "SDL_CreateWindow Error: " << SDL_GetError() << "\n";
        return false;
    }
    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) {
        std::cerr << "SDL_CreateRenderer Error: " << SDL_GetError() << "\n";
        return false;
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);

    if (TTF_Init() == 0) {
        ttfAvailable = true;
        font = TTF_OpenFont(fontPath.c_str(), fontSize);
        if (!font) {
            const char* candidates[] = {
                "C:/Windows/Fonts/segoeui.ttf",
                "C:/Windows/Fonts/arial.ttf",
                "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
                "/System/Library/Fonts/Supplemental/Arial.ttf"
            };
            for (auto p : candidates) {
                font = TTF_OpenFont(p, fontSize);
                if (font) break;
            }
        }
        if (!font) {
            std::cerr << "TTF_OpenFont failed: " << TTF_GetError() << "\n";
            ttfAvailable = false;
            TTF_Quit();
        }
    } else {
        std::cerr << "TTF_Init failed: " << TTF_GetError() << "\n";
        ttfAvailable = false;
    }
    return true;
}

bool RendererSDL::pollEvents(SimControls& controls) {
    SDL_Event e;
    static bool middleDown = false;
    static int lastMx = 0, lastMy = 0;

    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_QUIT) return false;
        if (e.type == SDL_KEYDOWN) {
            SDL_Keycode k = e.key.keysym.sym;
            if (k == SDLK_ESCAPE) return false;
            else if (k == SDLK_SPACE) controls.paused = !controls.paused;
            else if (k == SDLK_s) controls.requestSave = true;
            else if (k == SDLK_l) controls.requestLoad = true;
            else if (k == SDLK_LEFTBRACKET) controls.mutationProbability = std::max(0.0f, controls.mutationProbability - 0.01f);
            else if (k == SDLK_RIGHTBRACKET) controls.mutationProbability = std::min(1.0f, controls.mutationProbability + 0.01f);
            else if (k == SDLK_COMMA) controls.mutationStdDev = std::max(0.0f, controls.mutationStdDev - 0.001f);
            else if (k == SDLK_PERIOD) controls.mutationStdDev = std::min(1.0f, controls.mutationStdDev + 0.001f);
            else if (k == SDLK_h) controls.showHeatmap = !controls.showHeatmap;
            else if (k == SDLK_d) controls.showDensity = !controls.showDensity;
            else if (k == SDLK_g) controls.showLegend = !controls.showLegend;
            else if (k == SDLK_t) controls.showTrails = !controls.showTrails;
            else if (k == SDLK_v) controls.showVision = !controls.showVision;
            else if (k == SDLK_b) controls.showGrid = !controls.showGrid;
            else if (k == SDLK_m) controls.showMiniMap = !controls.showMiniMap;
            else if (k == SDLK_e) controls.showEnergyBars = !controls.showEnergyBars;
            else if (k == SDLK_z) controls.showStateLabels = !controls.showStateLabels;
            else if (k == SDLK_q) controls.showTraitGlow = !controls.showTraitGlow;
            else if (k == SDLK_y) controls.showBalancePanel = !controls.showBalancePanel;
            else if (k == SDLK_c) controls.cinematicMode = !controls.cinematicMode;
            else if (k == '1') controls.presetRequest = 1;
            else if (k == '2') controls.presetRequest = 2;
            else if (k == '3') controls.presetRequest = 3;
            else if (k == '4') controls.presetRequest = 4;
            else if (k == '5') controls.presetRequest = 5;
            else if (k == SDLK_n) { if (controls.paused) controls.singleStep = true; }
            else if (k == SDLK_EQUALS || k == SDLK_PLUS) controls.timeScale = std::min(8.0f, controls.timeScale * 1.25f);
            else if (k == SDLK_MINUS) controls.timeScale = std::max(0.125f, controls.timeScale / 1.25f);
            else if (k == SDLK_0) { camX = 0.0f; camY = 0.0f; camScale = static_cast<float>(winH) / static_cast<float>(map.getHeight()); }
            else if (k == SDLK_RIGHT) camX += 24.0f / camScale;
            else if (k == SDLK_LEFT) camX -= 24.0f / camScale;
            else if (k == SDLK_UP) camY -= 24.0f / camScale;
            else if (k == SDLK_DOWN) camY += 24.0f / camScale;
            else if (k == SDLK_f) followSelected = !followSelected;
            else if (k == SDLK_x && selected != INVALID_ENTITY && ecs.isAlive(selected)) {
                std::ofstream out("selected_entity.csv");
                out << "entity,species,x,y,energy,speed,vision,metabolism,reproThresh\n";
                SpeciesType sp = ecs.getSpecies(selected);
                auto p = ecs.getPosition(selected);
                auto eVal = ecs.getEnergy(selected).value;
                out << static_cast<int>(selected) << "," << speciesName(sp) << "," << p.x << "," << p.y << "," << eVal;
                if (sp != SpeciesType::Plant) {
                    auto t = ecs.getTraits(selected);
                    out << "," << t.speed << "," << t.vision << "," << t.metabolism << "," << t.reproductionThreshold;
                }
                out << "\n";
                std::cout << "Exported selected_entity.csv\n";
            }
            else if (k == SDLK_p || k == SDLK_o || k == SDLK_i) {
                float wx, wy;
                pixelToWorld(controls.mouseX, controls.mouseY, wx, wy);
                wx = std::max(0.0f, std::min(static_cast<float>(map.getWidth() - 1), wx));
                wy = std::max(0.0f, std::min(static_cast<float>(map.getHeight() - 1), wy));
                if (k == SDLK_p) spawnAt(SpeciesType::Plant, wx, wy, 18);
                else if (k == SDLK_o) spawnAt(SpeciesType::Prey, wx, wy, 6);
                else if (k == SDLK_i) spawnAt(SpeciesType::Predator, wx, wy, 3);
            }
        } else if (e.type == SDL_WINDOWEVENT) {
            if (e.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) { winW = e.window.data1; winH = e.window.data2; }
            else if (e.window.event == SDL_WINDOWEVENT_ENTER) controls.mouseInside = true;
            else if (e.window.event == SDL_WINDOWEVENT_LEAVE) controls.mouseInside = false;
        } else if (e.type == SDL_MOUSEMOTION) {
            controls.mouseX = e.motion.x;
            controls.mouseY = e.motion.y;
            controls.mouseInside = true;
            if (middleDown) {
                camX -= static_cast<float>(e.motion.x - lastMx) / camScale;
                camY -= static_cast<float>(e.motion.y - lastMy) / camScale;
            }
            lastMx = e.motion.x; lastMy = e.motion.y;
        } else if (e.type == SDL_MOUSEWHEEL) {
            float wxBefore, wyBefore;
            pixelToWorld(controls.mouseX, controls.mouseY, wxBefore, wyBefore);
            if (e.wheel.y > 0) camScale *= 1.2f;
            if (e.wheel.y < 0) camScale /= 1.2f;
            camScale = std::max(2.0f, std::min(180.0f, camScale));
            float wxAfter, wyAfter;
            pixelToWorld(controls.mouseX, controls.mouseY, wxAfter, wyAfter);
            camX += wxBefore - wxAfter;
            camY += wyBefore - wyAfter;
        } else if (e.type == SDL_MOUSEBUTTONDOWN) {
            if (e.button.button == SDL_BUTTON_MIDDLE) {
                middleDown = true; lastMx = e.button.x; lastMy = e.button.y;
            } else if (e.button.button == SDL_BUTTON_LEFT) {
                float wx, wy; pixelToWorld(e.button.x, e.button.y, wx, wy);
                const Uint8* keyState = SDL_GetKeyboardState(nullptr);
                bool shift = keyState[SDL_SCANCODE_LSHIFT] || keyState[SDL_SCANCODE_RSHIFT];
                bool ctrl = keyState[SDL_SCANCODE_LCTRL] || keyState[SDL_SCANCODE_RCTRL];
                bool alt = keyState[SDL_SCANCODE_LALT] || keyState[SDL_SCANCODE_RALT];
                wx = std::max(0.0f, std::min(static_cast<float>(map.getWidth() - 1), wx));
                wy = std::max(0.0f, std::min(static_cast<float>(map.getHeight() - 1), wy));

                if (shift) {
                    Entity p = ecs.createEntity();
                    ecs.addPosition(p, Position{ wx, wy }); ecs.addSpecies(p, SpeciesType::Plant);
                    ecs.addFood(p, Food{ 30.0f }); ecs.addEnergy(p, Energy{ 0.0f });
                    ecs.addVelocity(p, Velocity{}); ecs.addState(p, State{ AIState::Idle }); ecs.addAge(p, Age{ 0, 10000 });
                    selected = p;
                } else if (ctrl || alt) {
                    Entity a = ecs.createEntity();
                    auto rv = map.randomVelocity(alt ? 0.25f : 0.2f);
                    ecs.addPosition(a, Position{ wx, wy }); ecs.addVelocity(a, Velocity{ rv.first, rv.second });
                    ecs.addSpecies(a, alt ? SpeciesType::Predator : SpeciesType::Prey);
                    ecs.addEnergy(a, Energy{ alt ? 110.0f : 85.0f });
                    Traits t; t.speed = alt ? 0.38f : 0.32f; t.vision = alt ? 7.5f : 5.5f; t.metabolism = alt ? 1.2f : 1.0f; t.reproductionThreshold = alt ? 200.0f : 140.0f;
                    ecs.addTraits(a, t); ecs.addState(a, State{ alt ? AIState::Hunting : AIState::Searching });
                    ecs.addAge(a, Age{ 0, alt ? 3000 : 2000 }); ecs.addReproduction(a, Reproduction{ 0, alt ? 50 : 30 });
                    selected = a;
                } else {
                    Entity near = pickNearestEntity(wx, wy, 1.5f, nullptr);
                    if (near != INVALID_ENTITY) selected = near;
                }
            } else if (e.button.button == SDL_BUTTON_RIGHT) {
                float wx, wy; pixelToWorld(e.button.x, e.button.y, wx, wy);
                Entity near = pickNearestEntity(wx, wy, 1.5f, nullptr);
                if (near != INVALID_ENTITY) { ecs.destroyEntity(near); if (near == selected) selected = INVALID_ENTITY; }
            }
        } else if (e.type == SDL_MOUSEBUTTONUP) {
            if (e.button.button == SDL_BUTTON_MIDDLE) middleDown = false;
        }
    }
    clampCamera();
    return true;
}

void RendererSDL::worldToPixel(float wx, float wy, int& px, int& py) const {
    px = static_cast<int>((wx - camX) * camScale);
    py = static_cast<int>((wy - camY) * camScale);
}

void RendererSDL::pixelToWorld(int px, int py, float& wx, float& wy) const {
    wx = static_cast<float>(px) / camScale + camX;
    wy = static_cast<float>(py) / camScale + camY;
}

void RendererSDL::fillRect(int x, int y, int w, int h, SDL_Color col) {
    if (w <= 0 || h <= 0) return;
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, col.r, col.g, col.b, col.a);
    SDL_Rect r{ x, y, w, h };
    SDL_RenderFillRect(renderer, &r);
}

void RendererSDL::drawLine(int x1, int y1, int x2, int y2, SDL_Color col) {
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, col.r, col.g, col.b, col.a);
    SDL_RenderDrawLine(renderer, x1, y1, x2, y2);
}

void RendererSDL::drawCircle(int cx, int cy, int radius, SDL_Color col, bool filled) {
    if (radius <= 0) return;
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, col.r, col.g, col.b, col.a);
    for (int dy = -radius; dy <= radius; ++dy) {
        int dx = static_cast<int>(std::sqrt(static_cast<float>(radius * radius - dy * dy)));
        if (filled) SDL_RenderDrawLine(renderer, cx - dx, cy + dy, cx + dx, cy + dy);
        else { SDL_RenderDrawPoint(renderer, cx - dx, cy + dy); SDL_RenderDrawPoint(renderer, cx + dx, cy + dy); }
    }
}

void RendererSDL::drawPanel(int x, int y, int w, int h, SDL_Color col) {
    fillRect(x + 3, y + 4, w, h, SDL_Color{ 0, 0, 0, 95 });
    fillRect(x, y, w, h, col);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 28);
    SDL_Rect r{ x, y, w, h };
    SDL_RenderDrawRect(renderer, &r);
}

SDL_Color RendererSDL::energyColor(float energy) const {
    float e = std::max(0.0f, std::min(1.0f, energy / 200.0f));
    Uint8 r = static_cast<Uint8>(40 + 215 * e);
    Uint8 g = static_cast<Uint8>(80 + 120 * (1.0f - std::fabs(e - 0.5f) * 2.0f));
    Uint8 b = static_cast<Uint8>(160 * (1.0f - e));
    return SDL_Color{ r, g, b, 105 };
}

SDL_Color RendererSDL::speciesColor(SpeciesType sp, float energy) const {
    float e = std::max(0.0f, std::min(1.0f, energy / 200.0f));
    Uint8 bright = static_cast<Uint8>(120 + 135 * e);
    if (sp == SpeciesType::Plant) return SDL_Color{ 92, 190, 96, 255 };
    if (sp == SpeciesType::Prey) return SDL_Color{ 80, bright, 245, 255 };
    if (sp == SpeciesType::Predator) return SDL_Color{ bright, 74, 92, 255 };
    return SDL_Color{ 230, 230, 230, 255 };
}

const char* RendererSDL::speciesName(SpeciesType sp) const {
    switch (sp) { case SpeciesType::Plant: return "Plant"; case SpeciesType::Prey: return "Prey"; case SpeciesType::Predator: return "Predator"; default: return "None"; }
}

const char* RendererSDL::stateName(AIState st) const {
    switch (st) { case AIState::Idle: return "Idle"; case AIState::Searching: return "Searching"; case AIState::Hunting: return "Hunting"; case AIState::Fleeing: return "Fleeing"; case AIState::Eating: return "Eating"; case AIState::Reproducing: return "Reproducing"; case AIState::Resting: return "Resting"; case AIState::Wandering: return "Wandering"; default: return "Unknown"; }
}

RendererSDL::PopulationStats RendererSDL::collectStats() const {
    PopulationStats s;
    int traitCount = 0;
    for (auto e : ecs.allEntities()) {
        if (!ecs.isAlive(e)) continue;
        ++s.total;
        SpeciesType sp = const_cast<ECS&>(ecs).getSpecies(e);
        s.avgEnergy += const_cast<ECS&>(ecs).getEnergy(e).value;
        if (sp == SpeciesType::Plant) ++s.plants;
        else if (sp == SpeciesType::Prey) ++s.prey;
        else if (sp == SpeciesType::Predator) ++s.predators;
        if (sp != SpeciesType::Plant) {
            auto t = const_cast<ECS&>(ecs).getTraits(e);
            s.avgSpeed += t.speed; s.avgVision += t.vision; s.avgMetabolism += t.metabolism; ++traitCount;
        }
    }
    if (s.total) s.avgEnergy /= s.total;
    if (traitCount) { s.avgSpeed /= traitCount; s.avgVision /= traitCount; s.avgMetabolism /= traitCount; }
    return s;
}

bool RendererSDL::createTextTexture(const std::string& text, SDL_Color color, SDL_Texture*& outTex, int& outW, int& outH) {
    outTex = nullptr; outW = outH = 0;
    if (!ttfAvailable || !font || text.empty()) return false;
    SDL_Surface* surf = TTF_RenderText_Blended(font, text.c_str(), color);
    if (!surf) return false;
    outTex = SDL_CreateTextureFromSurface(renderer, surf);
    outW = surf->w; outH = surf->h;
    SDL_FreeSurface(surf);
    if (!outTex) return false;
    tmpTexturesToDestroy.push_back(outTex);
    return true;
}

void RendererSDL::drawTextAt(int x, int y, const std::string& text, SDL_Color color) {
    SDL_Texture* tex = nullptr; int w = 0, h = 0;
    if (createTextTexture(text, color, tex, w, h)) {
        SDL_Rect dst{ x, y, w, h };
        SDL_RenderCopy(renderer, tex, nullptr, &dst);
    }
}

void RendererSDL::drawTextLines(int x, int y, const std::vector<std::string>& lines, SDL_Color color, int lineGap) {
    for (const auto& line : lines) {
        SDL_Texture* tex = nullptr; int w = 0, h = 0;
        if (createTextTexture(line, color, tex, w, h)) {
            SDL_Rect dst{ x, y, w, h };
            SDL_RenderCopy(renderer, tex, nullptr, &dst);
            y += h + lineGap;
        } else y += 16 + lineGap;
    }
}

void RendererSDL::drawTerrainBackground(bool showGrid) {
    int x0, y0, x1, y1;
    worldToPixel(0, 0, x0, y0);
    worldToPixel(static_cast<float>(map.getWidth()), static_cast<float>(map.getHeight()), x1, y1);
    fillRect(x0, y0, x1 - x0, y1 - y0, SDL_Color{ 18, 24, 30, 255 });

    for (int y = 0; y < map.getHeight(); ++y) {
        for (int x = 0; x < map.getWidth(); ++x) {
            int px0, py0, px1, py1;
            worldToPixel(static_cast<float>(x), static_cast<float>(y), px0, py0);
            worldToPixel(static_cast<float>(x + 1), static_cast<float>(y + 1), px1, py1);
            SDL_Color c{ 30, 38, 34, 255 };
            switch (map.terrainAt(x, y)) {
            case TerrainType::Forest:   c = SDL_Color{ 24, 58, 38, 255 }; break;
            case TerrainType::Water:    c = SDL_Color{ 28, 58, 82, 255 }; break;
            case TerrainType::Mountain: c = SDL_Color{ 58, 56, 54, 255 }; break;
            default:                    c = SDL_Color{ 42, 48, 34, 255 }; break;
            }
            // subtle bands so the world has depth instead of a flat fill
            if ((x + y) % 7 == 0) { c.r = static_cast<Uint8>(std::min(255, c.r + 5)); c.g = static_cast<Uint8>(std::min(255, c.g + 5)); c.b = static_cast<Uint8>(std::min(255, c.b + 5)); }
            fillRect(px0, py0, std::max(1, px1 - px0), std::max(1, py1 - py0), c);
        }
    }

    if (!showGrid || camScale < 8.0f) return;
    SDL_Color minor{ 255, 255, 255, camScale > 20.0f ? 24 : 12 };
    for (int x = 0; x <= map.getWidth(); ++x) {
        int px, pyA, pyB; worldToPixel(static_cast<float>(x), 0, px, pyA); worldToPixel(static_cast<float>(x), static_cast<float>(map.getHeight()), px, pyB);
        drawLine(px, pyA, px, pyB, minor);
    }
    for (int y = 0; y <= map.getHeight(); ++y) {
        int pxA, py, pxB; worldToPixel(0, static_cast<float>(y), pxA, py); worldToPixel(static_cast<float>(map.getWidth()), static_cast<float>(y), pxB, py);
        drawLine(pxA, py, pxB, py, minor);
    }
}


void RendererSDL::drawWorldFrame() {
    int x0, y0, x1, y1;
    worldToPixel(0, 0, x0, y0);
    worldToPixel(static_cast<float>(map.getWidth()), static_cast<float>(map.getHeight()), x1, y1);
    SDL_Rect r{ x0, y0, x1 - x0, y1 - y0 };
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 55);
    SDL_RenderDrawRect(renderer, &r);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 90);
    SDL_Rect shadow{ x0 + 4, y0 + 4, x1 - x0, y1 - y0 };
    SDL_RenderDrawRect(renderer, &shadow);
}

void RendererSDL::drawHUD(double fps, double frameMs, const SimControls& controls, const PopulationStats& stats) {
    if (!ttfAvailable || !font || controls.cinematicMode) return;
    std::ostringstream l1, l2, l3, l4, l5;
    l1 << "EcoSim  |  " << (controls.paused ? "PAUSED" : "RUNNING") << "  |  " << std::fixed << std::setprecision(2) << controls.timeScale << "x";
    l2 << "FPS " << static_cast<int>(fps) << "  Frame " << static_cast<int>(frameMs) << "ms  Entities " << stats.total << "  Season " << controls.seasonName << " x" << std::setprecision(2) << controls.seasonPlantMultiplier;
    l3 << "Plants " << stats.plants << "   Prey " << stats.prey << "   Predators " << stats.predators;
    l4 << "Avg energy " << static_cast<int>(stats.avgEnergy) << "   speed " << std::setprecision(2) << stats.avgSpeed << "   vision " << stats.avgVision;
    l5 << "Mutation [ ] " << static_cast<int>(controls.mutationProbability * 100) << "%   std < > " << std::setprecision(3) << controls.mutationStdDev << "   Max gen " << controls.generation;
    std::ostringstream l6;
    l6 << "Overlays " << (controls.showHeatmap ? "H" : "-") << (controls.showDensity ? "D" : "-")
       << (controls.showTrails ? "T" : "-") << (controls.showVision ? "V" : "-")
       << "   Render " << (controls.showEnergyBars ? "bars " : "") << (controls.showTraitGlow ? "trait " : "") << (controls.showStateLabels ? "labels" : "");
    std::vector<std::string> lines{ l1.str(), l2.str(), l3.str(), l4.str(), l5.str(), l6.str() };
    if (!controls.eventLog.empty()) lines.push_back("Event: " + controls.eventLog.back());
    drawPanel(12, 12, 430, controls.eventLog.empty() ? 146 : 170, SDL_Color{ 8, 12, 18, 205 });
    drawTextLines(26, 24, lines, SDL_Color{ 236, 242, 246, 255 });
}

void RendererSDL::drawLegend(const SimControls& controls) {
    if (!ttfAvailable || !font || !controls.showLegend || controls.cinematicMode) return;
    int w = 420, h = 236;
    int x = winW - w - 12, y = 12;
    drawPanel(x, y, w, h, SDL_Color{ 8, 12, 18, 205 });
    drawTextAt(x + 14, y + 12, "Controls", SDL_Color{ 245, 245, 245, 255 });
    std::vector<std::string> lines{
        "Space pause | N step | +/- speed | 0 reset camera",
        "Mouse wheel zoom | middle-drag pan | arrows pan",
        "Left click select | right click delete",
        "Shift+click plant | Ctrl+click prey | Alt+click predator",
        "H heatmap | D density | T trails | V vision | B grid",
        "M minimap | E energy bars | Z labels | Q trait glow | Y balance",
        "1 balanced | 2 herbivore bloom | 3 predators | 4 evolution | 5 winter",
        "P plant patch | O prey herd | I predator pack at mouse",
        "F follow selected | X export selected | C cinematic"
    };
    drawTextLines(x + 14, y + 38, lines, SDL_Color{ 222, 226, 230, 255 }, 5);
}

void RendererSDL::drawMouseInfo(const SimControls& controls) {
    if (!controls.mouseInside || !ttfAvailable || !font || controls.cinematicMode) return;
    float wx, wy; pixelToWorld(controls.mouseX, controls.mouseY, wx, wy);
    int cx = static_cast<int>(std::floor(wx));
    int cy = static_cast<int>(std::floor(wy));
    if (cx < 0 || cy < 0 || cx >= map.getWidth() || cy >= map.getHeight()) return;

    int plants = 0, prey = 0, predators = 0;
    double eSum = 0.0; int count = 0;
    for (auto ent : ecs.allEntities()) {
        if (!ecs.isAlive(ent)) continue;
        auto pos = ecs.getPosition(ent);
        if (static_cast<int>(pos.x) == cx && static_cast<int>(pos.y) == cy) {
            SpeciesType sp = ecs.getSpecies(ent);
            if (sp == SpeciesType::Plant) ++plants; else if (sp == SpeciesType::Prey) ++prey; else if (sp == SpeciesType::Predator) ++predators;
            eSum += ecs.getEnergy(ent).value; ++count;
        }
    }
    std::ostringstream a, b;
    a << "Cell " << cx << ", " << cy << "  " << map.terrainName(map.terrainAt(cx, cy)) << "  |  " << count << " entities";
    b << "Plant " << plants << "  Prey " << prey << "  Pred " << predators << "  AvgE " << (count ? static_cast<int>(eSum / count) : 0);
    int bx = controls.mouseX + 14, by = controls.mouseY + 14;
    if (bx + 300 > winW) bx = controls.mouseX - 314;
    if (by + 62 > winH) by = controls.mouseY - 76;
    drawPanel(bx, by, 300, 62, SDL_Color{ 8, 12, 18, 215 });
    drawTextAt(bx + 10, by + 9, a.str(), SDL_Color{ 235, 235, 235, 255 });
    drawTextAt(bx + 10, by + 33, b.str(), SDL_Color{ 210, 220, 230, 255 });
}

void RendererSDL::drawSelectedPanel() {
    if (!ttfAvailable || !font || selected == INVALID_ENTITY || !ecs.isAlive(selected)) return;
    SpeciesType sp = ecs.getSpecies(selected);
    auto p = ecs.getPosition(selected);
    auto en = ecs.getEnergy(selected).value;
    auto age = ecs.getAge(selected);
    std::ostringstream a, b, c, d;
    a << "Selected #" << selected << "  " << speciesName(sp);
    b << "Position " << std::fixed << std::setprecision(1) << p.x << ", " << p.y << "   Energy " << static_cast<int>(en);
    c << "Age " << age.age << " / " << age.lifespan << "   State " << stateName(ecs.getState(selected).state);
    std::vector<std::string> lines{ a.str(), b.str(), c.str() };
    if (sp != SpeciesType::Plant) {
        auto t = ecs.getTraits(selected);
        d << "Speed " << std::setprecision(2) << t.speed << "   Vision " << t.vision << "   Metabolism " << t.metabolism << "   Gen " << t.generation;
        lines.push_back(d.str());
    } else {
        std::ostringstream f; f << "Food value " << ecs.getFood(selected).nutrition; lines.push_back(f.str());
    }
    int w = 390, h = 110;
    drawPanel(12, winH - h - 12, w, h, SDL_Color{ 8, 12, 18, 215 });
    drawTextLines(26, winH - h, lines, SDL_Color{ 238, 240, 242, 255 }, 5);
}

void RendererSDL::drawMiniChart(const PopulationStats& stats) {
    if (!ttfAvailable || !font) return;
    if (++historyFrameSkip >= 5) {
        historyFrameSkip = 0;
        historyPlants.push_back(stats.plants); historyPrey.push_back(stats.prey); historyPredators.push_back(stats.predators);
        const size_t maxN = 160;
        if (historyPlants.size() > maxN) { historyPlants.erase(historyPlants.begin()); historyPrey.erase(historyPrey.begin()); historyPredators.erase(historyPredators.begin()); }
    }
    int w = 360, h = 130, x = winW - w - 12, y = winH - h - 12;
    drawPanel(x, y, w, h, SDL_Color{ 8, 12, 18, 195 });
    drawTextAt(x + 12, y + 10, "Population trend", SDL_Color{ 235, 235, 235, 255 });
    int maxV = 1;
    for (int v : historyPlants) maxV = std::max(maxV, v);
    for (int v : historyPrey) maxV = std::max(maxV, v);
    for (int v : historyPredators) maxV = std::max(maxV, v);
    auto drawSeries = [&](const std::vector<int>& s, SDL_Color col) {
        if (s.size() < 2) return;
        for (size_t i = 1; i < s.size(); ++i) {
            int x1 = x + 12 + static_cast<int>((i - 1) * (w - 24) / 159.0f);
            int x2 = x + 12 + static_cast<int>(i * (w - 24) / 159.0f);
            int y1 = y + h - 14 - static_cast<int>(s[i - 1] * (h - 46) / static_cast<float>(maxV));
            int y2 = y + h - 14 - static_cast<int>(s[i] * (h - 46) / static_cast<float>(maxV));
            drawLine(x1, y1, x2, y2, col);
        }
    };
    drawSeries(historyPlants, SDL_Color{ 92, 190, 96, 230 });
    drawSeries(historyPrey, SDL_Color{ 80, 185, 245, 230 });
    drawSeries(historyPredators, SDL_Color{ 240, 74, 92, 230 });
    drawTextAt(x + 12, y + h - 27, "green plants   blue prey   red predators", SDL_Color{ 210, 210, 210, 255 });
}

void RendererSDL::drawEnergyHeatmap() {
    int W = map.getWidth(), H = map.getHeight();
    std::fill(heatEnergySum.begin(), heatEnergySum.end(), 0.0f);
    std::fill(heatCount.begin(), heatCount.end(), 0);
    for (auto e : ecs.allEntities()) {
        if (!ecs.isAlive(e)) continue;
        auto pos = ecs.getPosition(e);
        int ix = static_cast<int>(pos.x), iy = static_cast<int>(pos.y);
        if (ix < 0 || iy < 0 || ix >= W || iy >= H) continue;
        size_t idx = static_cast<size_t>(ix + iy * W);
        heatEnergySum[idx] += ecs.getEnergy(e).value;
        heatCount[idx]++;
    }
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
        size_t idx = static_cast<size_t>(x + y * W);
        if (!heatCount[idx]) continue;
        SDL_Color col = energyColor(heatEnergySum[idx] / heatCount[idx]);
        int px0, py0, px1, py1; worldToPixel(static_cast<float>(x), static_cast<float>(y), px0, py0); worldToPixel(static_cast<float>(x + 1), static_cast<float>(y + 1), px1, py1);
        fillRect(px0, py0, std::max(1, px1 - px0), std::max(1, py1 - py0), col);
    }
}

void RendererSDL::drawDensityOverlay(const SpatialHash* /*grid*/) {
    int W = map.getWidth(), H = map.getHeight();
    std::vector<int> counts(W * H, 0);
    for (auto e : ecs.allEntities()) {
        if (!ecs.isAlive(e)) continue;
        auto pos = ecs.getPosition(e);
        int ix = static_cast<int>(pos.x), iy = static_cast<int>(pos.y);
        if (ix >= 0 && iy >= 0 && ix < W && iy < H) counts[ix + iy * W]++;
    }
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
        int c = counts[x + y * W];
        if (c <= 1) continue;
        Uint8 alpha = static_cast<Uint8>(std::min(190, 24 + c * 12));
        int px0, py0, px1, py1; worldToPixel(static_cast<float>(x), static_cast<float>(y), px0, py0); worldToPixel(static_cast<float>(x + 1), static_cast<float>(y + 1), px1, py1);
        fillRect(px0, py0, std::max(1, px1 - px0), std::max(1, py1 - py0), SDL_Color{ 255, 255, 255, alpha });
    }
}

void RendererSDL::drawTrails() {
    for (auto& t : trails) {
        Entity e; int x, y; Uint8 a; std::tie(e, x, y, a) = t;
        if (!ecs.isAlive(e)) continue;
        SpeciesType sp = ecs.getSpecies(e);
        SDL_Color c = speciesColor(sp, 140.0f); c.a = a;
        drawCircle(x, y, 1, c, true);
        if (a > 8) a = static_cast<Uint8>(a - 4);
    }
}

void RendererSDL::drawAgents(const SimControls& controls) {
    if (trails.size() > maxTrailLen) trails.erase(trails.begin(), trails.begin() + (trails.size() - maxTrailLen));
    for (auto e : ecs.allEntities()) {
        if (!ecs.isAlive(e)) continue;
        auto pos = ecs.getPosition(e);
        float energy = ecs.getEnergy(e).value;
        SpeciesType sp = ecs.getSpecies(e);
        int px, py; worldToPixel(pos.x + 0.5f, pos.y + 0.5f, px, py);
        int radius = (sp == SpeciesType::Plant) ? std::max(2, static_cast<int>(camScale * 0.16f)) : std::max(3, static_cast<int>(camScale * 0.23f));
        if (sp != SpeciesType::Plant && controls.showTrails && trails.size() < maxTrailLen) trails.emplace_back(e, px, py, 105);

        if (controls.showVision && sp != SpeciesType::Plant) {
            auto tr = ecs.getTraits(e);
            drawCircle(px, py, static_cast<int>(tr.vision * camScale), SDL_Color{ 255, 255, 255, 18 }, false);
        }

        SDL_Color col = speciesColor(sp, energy);
        if (controls.showTraitGlow && sp != SpeciesType::Plant) {
            auto tr = ecs.getTraits(e);
            int glow = static_cast<int>((tr.speed + tr.vision * 0.04f) * camScale * 0.35f);
            drawCircle(px, py, std::max(radius + 2, glow), SDL_Color{ col.r, col.g, col.b, 32 }, false);
        }
        drawCircle(px + 1, py + 2, radius + 1, SDL_Color{ 0, 0, 0, 80 }, true);
        drawCircle(px, py, radius, col, true);
        if (sp == SpeciesType::Plant) {
            drawCircle(px - radius / 2, py - radius / 2, std::max(1, radius / 2), SDL_Color{ 180, 235, 130, 160 }, true);
        }
        if (controls.showEnergyBars && sp != SpeciesType::Plant) {
            int bw = std::max(10, radius * 4);
            int filled = static_cast<int>(bw * std::max(0.0f, std::min(1.0f, energy / 200.0f)));
            fillRect(px - bw / 2, py - radius - 9, bw, 3, SDL_Color{ 0, 0, 0, 120 });
            fillRect(px - bw / 2, py - radius - 9, filled, 3, energyColor(energy));
        }
        if (sp != SpeciesType::Plant) {
            auto v = ecs.getVelocity(e);
            int tx = px + static_cast<int>(v.vx * camScale * 2.2f);
            int ty = py + static_cast<int>(v.vy * camScale * 2.2f);
            drawLine(px, py, tx, ty, SDL_Color{ 255, 255, 255, 110 });
            if (controls.showStateLabels && ttfAvailable && font && camScale > 14.0f) {
                drawTextAt(px + radius + 3, py - radius - 4, stateName(ecs.getState(e).state), SDL_Color{ 232, 236, 240, 180 });
            }
        }
        if (e == selected) {
            drawCircle(px, py, radius + 5, SDL_Color{ 255, 235, 120, 230 }, false);
            drawCircle(px, py, radius + 6, SDL_Color{ 255, 235, 120, 120 }, false);
        }
    }
}


void RendererSDL::drawMiniMap() {
    if (!ttfAvailable || !font) return;
    const int w = 220;
    const int h = 96;
    const int x = winW - w - 12;
    const int y = winH - 260;
    drawPanel(x, y, w, h, SDL_Color{ 8, 12, 18, 185 });
    drawTextAt(x + 10, y + 8, "Minimap", SDL_Color{ 230, 235, 240, 255 });
    int mx = x + 10, my = y + 30, mw = w - 20, mh = h - 40;
    fillRect(mx, my, mw, mh, SDL_Color{ 18, 25, 31, 235 });
    for (int ty = 0; ty < map.getHeight(); ++ty) {
        for (int tx = 0; tx < map.getWidth(); ++tx) {
            SDL_Color c{ 42, 48, 34, 180 };
            switch (map.terrainAt(tx, ty)) {
            case TerrainType::Forest: c = SDL_Color{ 24, 70, 42, 180 }; break;
            case TerrainType::Water: c = SDL_Color{ 32, 86, 125, 180 }; break;
            case TerrainType::Mountain: c = SDL_Color{ 92, 86, 80, 180 }; break;
            default: break;
            }
            int px = mx + tx * mw / std::max(1, map.getWidth());
            int py = my + ty * mh / std::max(1, map.getHeight());
            fillRect(px, py, std::max(1, mw / std::max(1, map.getWidth())), std::max(1, mh / std::max(1, map.getHeight())), c);
        }
    }
    for (auto e : ecs.allEntities()) {
        if (!ecs.isAlive(e)) continue;
        auto p = ecs.getPosition(e);
        SpeciesType sp = ecs.getSpecies(e);
        int px = mx + static_cast<int>((p.x / std::max(1, map.getWidth())) * mw);
        int py = my + static_cast<int>((p.y / std::max(1, map.getHeight())) * mh);
        SDL_Color c = speciesColor(sp, ecs.getEnergy(e).value);
        fillRect(px, py, 2, 2, SDL_Color{ c.r, c.g, c.b, 210 });
    }
    int vx = mx + static_cast<int>((camX / std::max(1, map.getWidth())) * mw);
    int vy = my + static_cast<int>((camY / std::max(1, map.getHeight())) * mh);
    int vw = static_cast<int>((static_cast<float>(winW) / camScale / std::max(1, map.getWidth())) * mw);
    int vh = static_cast<int>((static_cast<float>(winH) / camScale / std::max(1, map.getHeight())) * mh);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 140);
    SDL_Rect view{ vx, vy, std::max(4, vw), std::max(4, vh) };
    SDL_RenderDrawRect(renderer, &view);
}

void RendererSDL::drawBalancePanel(const PopulationStats& stats) {
    if (!ttfAvailable || !font) return;
    int w = 390, h = 86, x = 12, y = 170;
    drawPanel(x, y, w, h, SDL_Color{ 8, 12, 18, 185 });
    double preyPerPred = stats.predators > 0 ? static_cast<double>(stats.prey) / stats.predators : static_cast<double>(stats.prey);
    double plantPerPrey = stats.prey > 0 ? static_cast<double>(stats.plants) / stats.prey : static_cast<double>(stats.plants);
    std::string status = "Stable";
    SDL_Color statusCol{ 180, 235, 185, 255 };
    if (stats.predators > 0 && preyPerPred < 3.0) { status = "Predator pressure high"; statusCol = SDL_Color{ 255, 160, 160, 255 }; }
    else if (stats.prey > 0 && plantPerPrey < 1.5) { status = "Food pressure high"; statusCol = SDL_Color{ 255, 210, 130, 255 }; }
    else if (stats.predators == 0 && stats.prey > 25) { status = "Predators extinct"; statusCol = SDL_Color{ 255, 170, 170, 255 }; }
    std::ostringstream a, b;
    a << "Ecosystem balance: " << status;
    b << std::fixed << std::setprecision(1) << "Plants/prey " << plantPerPrey << "   Prey/predator " << preyPerPred;
    drawTextAt(x + 14, y + 12, a.str(), statusCol);
    drawTextAt(x + 14, y + 38, b.str(), SDL_Color{ 220, 226, 232, 255 });
    int barX = x + 14, barY = y + 64, barW = w - 28;
    int total = std::max(1, stats.plants + stats.prey + stats.predators);
    int plantW = stats.plants * barW / total;
    int preyW = stats.prey * barW / total;
    fillRect(barX, barY, plantW, 6, SDL_Color{ 92, 190, 96, 210 });
    fillRect(barX + plantW, barY, preyW, 6, SDL_Color{ 80, 185, 245, 210 });
    fillRect(barX + plantW + preyW, barY, barW - plantW - preyW, 6, SDL_Color{ 240, 74, 92, 210 });
}

void RendererSDL::spawnAt(SpeciesType sp, float wx, float wy, int count) {
    static std::mt19937 rng{ std::random_device{}() };
    std::uniform_real_distribution<float> off(-2.5f, 2.5f);
    std::uniform_real_distribution<float> traitNoise(-0.08f, 0.08f);
    for (int i = 0; i < count; ++i) {
        float x = std::max(0.0f, std::min(static_cast<float>(map.getWidth() - 1), wx + off(rng)));
        float y = std::max(0.0f, std::min(static_cast<float>(map.getHeight() - 1), wy + off(rng)));
        Entity e = ecs.createEntity();
        ecs.addPosition(e, Position{ x, y });
        ecs.addSpecies(e, sp);
        ecs.addState(e, State{ sp == SpeciesType::Predator ? AIState::Hunting : (sp == SpeciesType::Prey ? AIState::Searching : AIState::Idle) });
        if (sp == SpeciesType::Plant) {
            ecs.addVelocity(e, Velocity{});
            ecs.addFood(e, Food{ 25.0f + static_cast<float>(rng() % 15) });
            ecs.addEnergy(e, Energy{ 0.0f });
            ecs.addAge(e, Age{ 0, 10000 });
        } else {
            auto rv = map.randomVelocity(sp == SpeciesType::Predator ? 0.28f : 0.22f);
            ecs.addVelocity(e, Velocity{ rv.first, rv.second });
            ecs.addEnergy(e, Energy{ sp == SpeciesType::Predator ? 115.0f : 90.0f });
            Traits t;
            t.speed = (sp == SpeciesType::Predator ? 0.42f : 0.34f) + traitNoise(rng);
            t.vision = (sp == SpeciesType::Predator ? 8.0f : 5.8f) + traitNoise(rng) * 10.0f;
            t.metabolism = (sp == SpeciesType::Predator ? 1.18f : 1.0f) + traitNoise(rng);
            t.reproductionThreshold = sp == SpeciesType::Predator ? 200.0f : 140.0f;
            ecs.addTraits(e, t);
            ecs.addAge(e, Age{ 0, sp == SpeciesType::Predator ? 3000 : 2000 });
            ecs.addReproduction(e, Reproduction{ 0, sp == SpeciesType::Predator ? 50 : 30 });
        }
        selected = e;
    }
}

Entity RendererSDL::pickNearestEntity(float wx, float wy, float maxDist, const SpatialHash* /*grid*/) const {
    Entity best = INVALID_ENTITY;
    float bestSq = maxDist * maxDist;
    for (auto e : ecs.allEntities()) {
        if (!ecs.isAlive(e)) continue;
        auto p = const_cast<ECS&>(ecs).getPosition(e);
        float dx = (p.x + 0.5f) - wx, dy = (p.y + 0.5f) - wy;
        float d2 = dx * dx + dy * dy;
        if (d2 < bestSq) { bestSq = d2; best = e; }
    }
    return best;
}

void RendererSDL::clampCamera() {
    float visibleW = static_cast<float>(winW) / camScale;
    float visibleH = static_cast<float>(winH) / camScale;
    if (visibleW >= map.getWidth()) camX = (map.getWidth() - visibleW) * 0.5f;
    else camX = std::max(0.0f, std::min(static_cast<float>(map.getWidth()) - visibleW, camX));
    if (visibleH >= map.getHeight()) camY = (map.getHeight() - visibleH) * 0.5f;
    else camY = std::max(0.0f, std::min(static_cast<float>(map.getHeight()) - visibleH, camY));
}

void RendererSDL::render(const SpatialHash* grid) {
    SimControls c;
    render(c, grid);
}

void RendererSDL::render(const SimControls& controls, const SpatialHash* grid) {
    if (!renderer) return;
    static uint64_t last = SDL_GetTicks64();
    uint64_t now = SDL_GetTicks64();
    uint64_t delta = std::max<uint64_t>(1, now - last);
    double frameMs = static_cast<double>(delta);
    double fps = 1000.0 / frameMs;
    last = now;

    if (followSelected && selected != INVALID_ENTITY && ecs.isAlive(selected)) {
        auto p = ecs.getPosition(selected);
        camX = p.x - static_cast<float>(winW) / (2.0f * camScale);
        camY = p.y - static_cast<float>(winH) / (2.0f * camScale);
        clampCamera();
    }

    PopulationStats stats = collectStats();

    SDL_SetRenderDrawColor(renderer, 14, 18, 24, 255);
    SDL_RenderClear(renderer);

    drawTerrainBackground(controls.showGrid);
    if (controls.showHeatmap) drawEnergyHeatmap();
    if (controls.showDensity) drawDensityOverlay(grid);
    if (controls.showTrails) drawTrails();
    drawAgents(controls);
    drawWorldFrame();

    drawHUD(fps, frameMs, controls, stats);
    drawLegend(controls);
    if (!controls.cinematicMode) {
        drawMouseInfo(controls);
        drawSelectedPanel();
        drawMiniChart(stats);
        if (controls.showMiniMap) drawMiniMap();
        if (controls.showBalancePanel) drawBalancePanel(stats);
    }

    SDL_RenderPresent(renderer);
    for (auto t : tmpTexturesToDestroy) if (t) SDL_DestroyTexture(t);
    tmpTexturesToDestroy.clear();
}

bool RendererSDL::saveState(const std::string& filename) {
    std::ofstream out(filename, std::ios::out);
    if (!out.is_open()) return false;
    out << map.getWidth() << " " << map.getHeight() << "\n";
    for (auto e : ecs.allEntities()) {
        if (!ecs.isAlive(e)) continue;
        SpeciesType sp = ecs.getSpecies(e);
        auto pos = ecs.getPosition(e);
        auto vel = ecs.getVelocity(e);
        auto energy = ecs.getEnergy(e);
        auto age = ecs.getAge(e);
        out << static_cast<int>(sp) << " " << pos.x << " " << pos.y << " " << vel.vx << " " << vel.vy << " " << energy.value << " " << age.age << " " << age.lifespan;
        if (sp != SpeciesType::Plant) {
            auto traits = ecs.getTraits(e);
            auto repro = ecs.getReproduction(e);
            out << " " << traits.speed << " " << traits.vision << " " << traits.metabolism << " " << traits.reproductionThreshold << " " << repro.cooldown << " " << repro.cooldownMax;
        } else {
            auto food = ecs.getFood(e);
            out << " " << food.nutrition;
        }
        out << "\n";
    }
    std::cout << "Saved state to " << filename << "\n";
    return true;
}

bool RendererSDL::loadState(const std::string& filename) {
    std::ifstream in(filename, std::ios::in);
    if (!in.is_open()) {
        std::cout << "Failed to open state file: " << filename << "\n";
        return false;
    }
    int w = 0, h = 0; in >> w >> h;
    std::vector<Entity> existing;
    for (auto e : ecs.allEntities()) if (ecs.isAlive(e)) existing.push_back(e);
    for (auto e : existing) ecs.destroyEntity(e);
    trails.clear(); historyPlants.clear(); historyPrey.clear(); historyPredators.clear();

    while (true) {
        int spInt = -1;
        if (!(in >> spInt)) break;
        SpeciesType sp = static_cast<SpeciesType>(spInt);
        float px, py, vx, vy, en; int age, lifespan;
        if (!(in >> px >> py >> vx >> vy >> en >> age >> lifespan)) break;
        Entity ent = ecs.createEntity();
        ecs.addPosition(ent, Position{ px, py }); ecs.addVelocity(ent, Velocity{ vx, vy }); ecs.addEnergy(ent, Energy{ en });
        ecs.addAge(ent, Age{ age, lifespan }); ecs.addState(ent, State{ AIState::Idle }); ecs.addSpecies(ent, sp);
        if (sp != SpeciesType::Plant) {
            float speed, vision, metabolism, reproThresh; int cooldown, cooldownMax;
            in >> speed >> vision >> metabolism >> reproThresh >> cooldown >> cooldownMax;
            ecs.addTraits(ent, Traits{ speed, vision, metabolism, reproThresh });
            ecs.addReproduction(ent, Reproduction{ cooldown, cooldownMax });
        } else {
            float nutrition; in >> nutrition;
            ecs.addFood(ent, Food{ nutrition });
        }
    }
    std::cout << "Loaded state from " << filename << "\n";
    return true;
}
