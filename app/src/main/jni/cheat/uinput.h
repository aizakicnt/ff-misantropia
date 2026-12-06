#pragma once
#include <cstdint>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>
#include <linux/uinput.h>
#include <sys/ioctl.h>
namespace ui {
static int g_fd = -1;
inline bool init(int sw, int sh) {
    g_fd = open("/dev/uinput", O_WRONLY | O_NONBLOCK);
    if (g_fd < 0) return false;
    ioctl(g_fd, UI_SET_EVBIT, EV_ABS); ioctl(g_fd, UI_SET_EVBIT, EV_KEY); ioctl(g_fd, UI_SET_EVBIT, EV_SYN);
    ioctl(g_fd, UI_SET_ABSBIT, ABS_X); ioctl(g_fd, UI_SET_ABSBIT, ABS_Y);
    ioctl(g_fd, UI_SET_ABSBIT, ABS_MT_POSITION_X); ioctl(g_fd, UI_SET_ABSBIT, ABS_MT_POSITION_Y);
    ioctl(g_fd, UI_SET_ABSBIT, ABS_MT_SLOT); ioctl(g_fd, UI_SET_ABSBIT, ABS_MT_TRACKING_ID);
    ioctl(g_fd, UI_SET_KEYBIT, BTN_TOUCH); ioctl(g_fd, UI_SET_PROPBIT, INPUT_PROP_DIRECT);
    struct uinput_user_dev dev{}; snprintf(dev.name, UINPUT_MAX_NAME_SIZE, "misantropia");
    dev.id.bustype = BUS_VIRTUAL; dev.id.vendor = 0x4D49; dev.id.product = 0x5341; dev.id.version = 1;
    dev.absmax[ABS_X] = sw; dev.absmax[ABS_Y] = sh; dev.absmax[ABS_MT_POSITION_X] = sw; dev.absmax[ABS_MT_POSITION_Y] = sh;
    dev.absmax[ABS_MT_SLOT] = 9; dev.absmax[ABS_MT_TRACKING_ID] = 0xFFFF;
    if (write(g_fd, &dev, sizeof(dev)) < 0) { close(g_fd); g_fd = -1; return false; }
    ioctl(g_fd, UI_DEV_CREATE); usleep(120000); return true;
}
inline void emit(int type, int code, int val) { struct input_event ev{}; ev.type=(uint16_t)type; ev.code=(uint16_t)code; ev.value=val; write(g_fd, &ev, sizeof(ev)); }
inline void sync() { emit(EV_SYN, SYN_REPORT, 0); }
inline void down(int x, int y) { emit(EV_ABS, ABS_MT_SLOT, 0); emit(EV_ABS, ABS_MT_TRACKING_ID, 100); emit(EV_ABS, ABS_MT_POSITION_X, x); emit(EV_ABS, ABS_MT_POSITION_Y, y); emit(EV_KEY, BTN_TOUCH, 1); sync(); }
inline void move(int x, int y) { emit(EV_ABS, ABS_MT_POSITION_X, x); emit(EV_ABS, ABS_MT_POSITION_Y, y); sync(); }
inline void up() { emit(EV_ABS, ABS_MT_SLOT, 0); emit(EV_ABS, ABS_MT_TRACKING_ID, -1); emit(EV_KEY, BTN_TOUCH, 0); sync(); }
inline void destroy() { if (g_fd >= 0) { ioctl(g_fd, UI_DEV_DESTROY); close(g_fd); g_fd = -1; } }
}
