// 원본 tc-slate/src/lib/timecode.ts를 옮긴 것
#include "timecode.h"
#include <QTime>
#include <cmath>

const FpsMode FPS_MODES[FPS_MODE_COUNT] = {
    {23.976, false, "23.976"}, {24, false, "24"},           {25, false, "25"},
    {29.97, false, "29.97"},   {29.97, true, "29.97 DF"},   {30, false, "30"},
};

int msOfDayNow() { return QTime::currentTime().msecsSinceStartOfDay(); }

// SMPTE 29.97 드롭프레임: 10분 단위를 뺀 매 분 시작에서 프레임 00·01을 건너뛴다
static Tc computeDfTc(int ms)
{
    int fn = int(std::floor(ms / 1000.0 * (30000.0 / 1001) + 1e-6));
    const int chunks = fn / 17982; // 10분당 실제 프레임 수
    const int rem = fn % 17982;
    fn += 18 * chunks + (rem > 1 ? 2 * ((rem - 2) / 1798) : 0);
    return {fn / 108000 % 24, fn / 1800 % 60, fn / 30 % 60, fn % 30};
}

Tc computeTc(int ms, const FpsMode &mode)
{
    if (mode.drop)
        return computeDfTc(ms);
    const int maxFrame = int(std::ceil(mode.fps)) - 1;
    const int f = int(std::floor(ms % 1000 / 1000.0 * mode.fps + 1e-6));
    return {ms / 3600000, ms / 60000 % 60, ms / 1000 % 60, std::min(f, maxFrame)};
}
