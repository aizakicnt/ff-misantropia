#pragma once
#include <cmath>
#include "esp.h"
namespace aim {
struct Config { bool on = false; int fovPx = 200; int smooth = 3; float sw = 1080; float sh = 2400; };
static Config cfg;
inline const esp::Player* select(const std::vector<esp::Player>& list, const esp::Mat4& vp) {
    if (!cfg.on) return nullptr;
    float cx = cfg.sw * 0.5f, cy = cfg.sh * 0.5f;
    const esp::Player* best = nullptr; float bestD2 = (float)cfg.fovPx * (float)cfg.fovPx;
    for (const auto& p : list) {
        float sx, sy; if (!esp::world_to_screen(vp, p.head, (int)cfg.sw, (int)cfg.sh, sx, sy)) continue;
        float dx = sx - cx, dy = sy - cy, d2 = dx*dx + dy*dy;
        if (d2 < bestD2) { bestD2 = d2; best = &p; }
    }
    return best;
}
inline bool delta_to(const esp::Player& p, const esp::Mat4& vp, float& outDx, float& outDy) {
    float sx, sy; if (!esp::world_to_screen(vp, p.head, (int)cfg.sw, (int)cfg.sh, sx, sy)) return false;
    outDx = (sx - (cfg.sw * 0.5f)) / (float)cfg.smooth;
    outDy = (sy - (cfg.sh * 0.5f)) / (float)cfg.smooth;
    return true;
}
}
