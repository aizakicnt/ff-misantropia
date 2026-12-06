#pragma once
#include <cmath>
#include <vector>
#include <cstdint>
#include "memory.h"
namespace esp {
struct Mat4 { float m[16]; };
struct Vec3 { float x, y, z; };
inline bool world_to_screen(const Mat4& vp, const Vec3& w, int sw, int sh, float& sx, float& sy) {
    float cx = vp.m[0]*w.x + vp.m[4]*w.y + vp.m[8]*w.z  + vp.m[12];
    float cy = vp.m[1]*w.x + vp.m[5]*w.y + vp.m[9]*w.z  + vp.m[13];
    float cw = vp.m[3]*w.x + vp.m[7]*w.y + vp.m[11]*w.z + vp.m[15];
    if (cw < 0.001f) return false;
    sx = ((cx/cw) * 0.5f + 0.5f) * sw;
    sy = (1.0f - ((cy/cw) * 0.5f + 0.5f)) * sh;
    return true;
}
struct Player { uintptr_t addr; Vec3 head; Vec3 feet; int hp; int team; int distM; char name[32]; bool alive; };
inline void collect(uintptr_t my_player, uintptr_t player_list, int count, int my_team, std::vector<Player>& out) {
    out.clear();
    for (int i = 0; i < count; ++i) {
        uintptr_t plr = mem::rd<uintptr_t>(player_list + 0x20 + i * 8);
        if (!plr || plr == my_player) continue;
        Player p{}; p.addr = plr;
        p.hp = mem::rd<int>(plr + 0x9C, 0); p.team = mem::rd<int>(plr + 0x78, -1);
        if (p.hp <= 0 || p.team == my_team) continue;
        uintptr_t tr = mem::rd<uintptr_t>(plr + 0x50, 0); if (!tr) continue;
        p.head = mem::rd<Vec3>(tr + 0xA8); p.feet = mem::rd<Vec3>(tr + 0xA8 + 0x0C);
        Vec3 me = mem::rd<Vec3>(my_player + 0x50);
        p.distM = (int)(std::sqrt(pow(p.head.x-me.x,2)+pow(p.head.y-me.y,2)+pow(p.head.z-me.z,2)) / 100.f);
        uintptr_t nm_ptr = mem::rd<uintptr_t>(plr + 0x60, 0);
        if (nm_ptr) mem::readv(nm_ptr, p.name, sizeof(p.name) - 1); else p.name[0] = 0;
        out.push_back(p);
    }
}
}
