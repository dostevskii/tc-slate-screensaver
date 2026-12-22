#include "options.h"
#include "timecode.h"
#include <QSettings>

const FieldDef FIELD_DEFS[FIELD_COUNT] = {
    {"roll", "ROLL", 285, 338, 200, 92, 54},
    {"scene", "SCENE", 518, 338, 405, 92, 54},
    {"take", "TAKE", 968, 338, 200, 92, 54},
    {"camTop", "CAM", 1100, 478, 84, 64, 42},
    {"prod", "PROD", 292, 602, 555, 80, 38},
    {"showNo", "SHOW#", 906, 612, 268, 70, 36},
    {"dir", "DIR", 292, 704, 878, 78, 38},
    {"camRow", "CAM (bottom)", 292, 800, 878, 60, 38},
};

static QSettings settings()
{
    return QSettings(QSettings::IniFormat, QSettings::UserScope, "tc-slate-screensaver", "options");
}

// 손상된 값은 기본값으로 되돌린다
static int readIndex(const QSettings &s, const char *key, int count, int fallback)
{
    bool ok;
    const int v = s.value(key).toInt(&ok);
    return ok && v >= 0 && v < count ? v : fallback;
}

Options Options::load()
{
    const QSettings s = settings();
    Options o;
    o.theme = Theme(readIndex(s, "theme", 3, 0));
    o.backlight = Backlight(readIndex(s, "backlight", 3, 0));
    o.open = s.value("open", o.open).toBool();
    o.korean = s.value("korean", o.korean).toBool();
    o.fpsIndex = readIndex(s, "fps", FPS_MODE_COUNT, o.fpsIndex);
    for (int i = 0; i < FIELD_COUNT; ++i)
        // 따옴표 없이 쉼표를 쓴 값은 목록으로 읽히므로 다시 합친다
        o.fields[i] = s.value(QString("fields/") + FIELD_DEFS[i].key).toStringList().join(", ");
    return o;
}

bool Options::save() const
{
    QSettings s = settings();
    s.setValue("theme", int(theme));
    s.setValue("backlight", int(backlight));
    s.setValue("open", open);
    s.setValue("korean", korean);
    s.setValue("fps", fpsIndex);
    for (int i = 0; i < FIELD_COUNT; ++i)
        s.setValue(QString("fields/") + FIELD_DEFS[i].key, fields[i]);
    s.sync();
    return s.status() == QSettings::NoError;
}
