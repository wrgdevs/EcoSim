#pragma once
#include <utility>
#include <cmath>

static inline float distanceSq(float ax, float ay, float bx, float by) {
    float dx = ax - bx;
    float dy = ay - by;
    return dx * dx + dy * dy;
}

// normalize a vector, if zero returns (0,0)
static inline std::pair<float, float> normalize(float x, float y) {
    float len = std::sqrt(x * x + y * y);
    if (len <= 1e-6f) return { 0.0f, 0.0f };
    return { x / len, y / len };
}