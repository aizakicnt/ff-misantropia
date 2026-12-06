#pragma once
#include "memory.h"
namespace visual {
inline void set_wallhack(bool on, uintptr_t addr) { if (addr) mem::wr<uint8_t>(addr, on ? 0x00 : 0x01); }
inline void set_unlock(uintptr_t base, int count, bool on) {
    if (!base) return;
    for (int i = 0; i < count; ++i) {
        uintptr_t entry = mem::rd<uintptr_t>(base + 0x20 + i * 8);
        if (entry) mem::wr<uint8_t>(entry + 0x40, on ? 1 : 0);
    }
}
}
