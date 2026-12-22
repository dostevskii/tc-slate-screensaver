#pragma once

struct Tc {
    int h, m, s, f;
    bool operator==(const Tc &o) const { return h == o.h && m == o.m && s == o.s && f == o.f; }
};

struct FpsMode {
    double fps;
    bool drop;
    const char *label;
};

constexpr int FPS_MODE_COUNT = 6;
extern const FpsMode FPS_MODES[FPS_MODE_COUNT];

int msOfDayNow();
Tc computeTc(int msOfDay, const FpsMode &mode);
