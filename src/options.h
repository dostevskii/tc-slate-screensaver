#pragma once
#include <QString>
#include <array>

enum class Theme { Auto, Day, Night };
enum class Backlight { Auto, On, Off };

// 필기 영역 (원본 Slate.tsx의 FIELD_DEFS). DATE는 자동이라 옵션에 없다.
struct FieldDef {
    const char *key;
    const char *label;
    double x, y, w, h;
    int size;
};
constexpr int FIELD_COUNT = 8;
extern const FieldDef FIELD_DEFS[FIELD_COUNT];

struct Options {
    Theme theme = Theme::Auto;
    Backlight backlight = Backlight::Auto;
    bool open = true;
    bool korean = false; // 옵션 창의 언어
    int fpsIndex = 1; // 24fps
    std::array<QString, FIELD_COUNT> fields;

    static Options load();
    bool save() const;
};
