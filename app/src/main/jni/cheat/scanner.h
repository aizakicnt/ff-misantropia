#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <cstdio>
#include <cstring>
#include "memory.h"
namespace scan {
struct Module { std::string name; uintptr_t base; size_t size; };
inline Module find_module(const std::string& name, int pid) {
    Module out{name, 0, 0};
    char path[64]; snprintf(path, sizeof(path), "/proc/%d/maps", pid);
    FILE* f = fopen(path, "r"); if (!f) return out;
    char line[512];
    while (fgets(line, sizeof(line), f)) {
        uintptr_t start, end; char perms[8], modpath[256];
        if (sscanf(line, "%lx-%lx %7s %*s %*s %*s %255s", &start, &end, perms, modpath) < 4) continue;
        if (modpath[0] != '/') continue;
        std::string p(modpath);
        if (p.size() >= name.size() && p.compare(p.size()-name.size(), name.size(), name) == 0) {
            if (perms[0] == 'r' && out.base == 0) { out.base = start; out.size = end - start; }
            else if (perms[0] == 'r') { out.size += (end - start); }
        }
    }
    fclose(f); return out;
}
inline std::vector<uint8_t> dump_module(const Module& m) {
    std::vector<uint8_t> buf(m.size);
    if (!mem::readv(m.base, buf.data(), m.size)) buf.clear();
    return buf;
}
struct Pattern { std::vector<uint8_t> bytes; std::vector<uint8_t> mask; };
inline Pattern parse_pattern(const char* pat) {
    Pattern p; const char* s = pat;
    while (*s) {
        while (*s == ' ') ++s;
        if (!*s) break;
        if (*s == '?') { p.bytes.push_back(0); p.mask.push_back(0); ++s; if (*s == '?') ++s; }
        else {
            auto hex = [](char c)->int {
                if (c>='0'&&c<='9') return c-'0'; if (c>='A'&&c<='F') return c-'A'+10;
                if (c>='a'&&c<='f') return c-'a'+10; return -1;
            };
            int hi = hex(*s), lo = hex(*(s+1));
            if (hi < 0 || lo < 0) break;
            p.bytes.push_back((hi<<4)|lo); p.mask.push_back(1); s += 2;
        }
    }
    return p;
}
inline uintptr_t find(const Module& m, const std::vector<uint8_t>& buf, const Pattern& p) {
    if (p.bytes.empty() || buf.size() < p.bytes.size()) return 0;
    size_t n = p.bytes.size();
    for (size_t i = 0; i + n <= buf.size(); ++i) {
        bool ok = true;
        for (size_t j = 0; j < n; ++j) if (p.mask[j] && buf[i+j] != p.bytes[j]) { ok = false; break; }
        if (ok) return m.base + i;
    }
    return 0;
}
}
