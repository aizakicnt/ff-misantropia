#pragma once
#include <cstdint>
#include <sys/uio.h>
#include <unistd.h>
#include <cerrno>
#include <cstring>
namespace mem {
static int g_pid = -1;
inline void set_pid(int pid) { g_pid = pid; }
inline int pid() { return g_pid; }
inline bool readv(uintptr_t addr, void* buf, size_t n) {
    if (g_pid <= 0) return false;
    struct iovec l { buf, n }; struct iovec r { reinterpret_cast<void*>(addr), n };
    ssize_t got = process_vm_readv(g_pid, &l, 1, &r, 1, 0);
    return got == (ssize_t)n;
}
inline bool writev(uintptr_t addr, const void* buf, size_t n) {
    if (g_pid <= 0) return false;
    struct iovec l { const_cast<void*>(buf), n }; struct iovec r { reinterpret_cast<void*>(addr), n };
    ssize_t got = process_vm_writev(g_pid, &l, 1, &r, 1, 0);
    return got == (ssize_t)n;
}
template<typename T> inline T rd(uintptr_t addr, T def = T{}) {
    T out{}; if (readv(addr, &out, sizeof(T))) return out; return def;
}
template<typename T> inline bool wr(uintptr_t addr, T val) {
    return writev(addr, &val, sizeof(T));
}
}
