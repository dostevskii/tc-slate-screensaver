#include "slate.h"
#include <QEasingCurve>
#include <QFontDatabase>
#include <QPaintEvent>
#include <QPainter>
#include <QPainterPath>
#include <QSvgRenderer>

// 좌표·색·시간 값은 모두 원본 tc-slate/src/components와 index.css에서 가져온 것
constexpr double CANVAS_W = 1440, CANVAS_H = 1024;
constexpr double OPEN_DEG = -13.13;
constexpr int OPEN_MS = 450, CLOSE_MS = 130, HOLD_MS = 700;
// 재생 명령부터 "딱" 소리가 들리기까지 (0.056초는 녹음 앞부분)
#ifdef Q_OS_WIN
constexpr int SOUND_LEAD_MS = CLOSE_MS; // PlaySound 실측 약 0.15초. 닫히기 시작할 때보다 앞당길 수는 없다
#else
constexpr int SOUND_LEAD_MS = 90; // pw-play 실측
#endif
const QRectF STICK_TOP(248.74, 131.74, 942.591, 89.652);
const QPointF HINGE(STICK_TOP.x() + 40.6, STICK_TOP.y() + 27.1);
const QRectF STICK_SWEEP(235, -80, 965, 320); // 위쪽 스틱이 열리고 닫히며 지나가는 곳
const QRectF BEZEL(348.41, 452.47, 747.866, 134.291);
const QRectF BACKLIGHT(257.15, 317.27, 925.696, 378.052);
constexpr double DIGIT_X[8] = {370.86, 451.58, 554.18, 634.91, 737.51, 818.25, 920.85, 1001.58};
constexpr double DIGIT_Y = 470.91, DIGIT_W = 70.597, DIGIT_H = 97.4;
const QColor LED_ON("#FF2525"), LED_OFF("#500D0D"), INK("#111111");
const QColor STAGE[2] = {"#FAFAFA", "#202020"};
const QColor BACKLIGHT_OFF[2] = {"#EEEEEE", "#707070"};
const QColor BACKLIGHT_ON[2] = {"#D4EEF4", "#A2EEFF"};

struct Art {
    const char *name;
    QRectF rect;
};
const Art UNDER[] = {
    {"title", {-1.66, 33.19, 1439.198, 72.576}},
    {"sticks-bottom", {248.73, 221.41, 942.531, 89.652}},
};
const Art OVER[] = {
    {"bracket", {266.25, 137.55, 177.651, 167.712}},
    {"bolts", {277.23, 146.32, 153.268, 149.599}},
    {"base-plate", {248.73, 311.06, 942.531, 597.282}},
    {"acrylic-plate", {253.45, 313.05, 933.104, 591.308}},
    {"email", {669.47, 987.96, 101.3, 9.44}},
};
const Art LABELS[] = {
    {"label-roll", {264.76, 330.43, 10.968, 70.224}},
    {"label-scene", {507.9, 330.43, 10.968, 88.224}},
    {"label-take", {950.2, 330.43, 12.451, 70.224}},
    {"label-fps", {282.82, 455.24, 35.953, 16.224}},
    {"label-cam-h", {1116.51, 456.24, 39.72, 16.224}},
    {"label-prod", {264.76, 605.43, 10.968, 70.224}},
    {"label-dir", {264.81, 706.95, 10.904, 52.224}},
    {"label-cam-v", {263.87, 808.46, 12.72, 52.224}},
    {"label-show-no", {868.67, 687.67, 31.681, 9.763}},
    {"label-date", {868.8, 889.8, 24.336, 9.555}},
    {"label-tc-slate", {306.09, 896.29, 24.736, 4.128}},
    {"label-copyright", {1050.04, 896.29, 61.514, 4.128}},
};
const QRectF LINES[] = {
    {497.58, 325.65, 4, 119.279},  {937.64, 325.65, 4, 119.279}, {262.1, 591.81, 915.792, 4},
    {262.1, 693.32, 599.621, 4},   {904.41, 693.32, 273.486, 4}, {262.1, 794.84, 915.792, 4},
    {337.42, 896.35, 524.309, 4},  {899.08, 896.35, 145.502, 4},
};

// 7세그먼트 꼭짓점 (70.5971 x 97.3998, a~g 순서)
const QPolygonF SEGMENTS[7] = {
    QPolygonF({{24.2735, 9.08727}, {17.9154, 1.50762}, {22.2063, 0}, {63.4187, 0}, {68.0914, 2.69782}, {60.4178, 9.08727}}),
    QPolygonF({{61.0755, 9.96428}, {68.9371, 3.63746}, {70.5971, 8.14767}, {64.3956, 43.1331}, {58.7265, 47.6746}, {54.9993, 43.1331}}),
    QPolygonF({{53.3708, 94.6873}, {47.1379, 87.2016}, {53.0576, 54.0015}, {58.758, 49.3973}, {62.5165, 53.8135}, {55.8138, 90.7409}}),
    QPolygonF({{2.4743, 94.0922}, {10.1792, 87.7028}, {46.2609, 87.9533}, {52.4625, 95.4077}, {47.827, 97.099}, {6.79659, 96.7858}}),
    QPolygonF({{15.4725, 53.6569}, {11.62, 49.1781}, {6.07621, 53.8449}, {0, 87.3895}, {1.65996, 93.3405}, {9.52151, 86.8571}}),
    QPolygonF({{23.4591, 9.68239}, {16.9757, 2.25934}, {14.8774, 5.36011}, {8.08069, 43.0078}, {11.9644, 47.4867}, {17.4143, 43.0078}}),
    QPolygonF({{12.6849, 48.489}, {18.1974, 43.7909}, {54.2164, 43.9788}, {57.8497, 48.5516}, {52.3372, 53.1245}, {16.2555, 52.8739}}),
};
const char *const DIGIT_SEGMENTS[10] = {"abcdef", "bc",     "abdeg", "abcdg",   "bcfg",
                                        "acdfg",  "acdefg", "abc",   "abcdefg", "abcdfg"};

static void drawSvg(QPainter &p, const QString &dir, const Art &art)
{
    QSvgRenderer(QString(":/assets/%1/%2.svg").arg(dir, art.name)).render(&p, art.rect);
}

static QString themeDir(int night) { return night ? "night" : "day"; }

static QColor mix(const QColor &a, const QColor &b, double t)
{
    return QColor::fromRgbF(a.redF() + (b.redF() - a.redF()) * t, a.greenF() + (b.greenF() - a.greenF()) * t,
                            a.blueF() + (b.blueF() - a.blueF()) * t);
}

static QEasingCurve cssEase()
{
    QEasingCurve c(QEasingCurve::BezierSpline);
    c.addCubicBezierSegment({0.25, 0.1}, {0.25, 1}, {1, 1});
    return c;
}

static void slideTo(QVariantAnimation &anim, double target, int ms, const QEasingCurve &curve)
{
    const double from = anim.currentValue().toDouble();
    anim.stop();
    anim.setDuration(ms);
    anim.setEasingCurve(curve);
    anim.setStartValue(from);
    anim.setEndValue(target);
    anim.start();
}

static void jumpTo(QVariantAnimation &anim, double value)
{
    anim.setStartValue(value);
    anim.setEndValue(value);
}

SlateWidget::SlateWidget(const Options &options, QWidget *parent)
    : QWidget(parent), m_options(options), m_date(QDate::currentDate())
{
    setAttribute(Qt::WA_OpaquePaintEvent);

    m_night = wantsNight();
    jumpTo(m_nightAnim, m_night);
    jumpTo(m_backlightAnim, options.backlight == Backlight::Auto ? m_night : options.backlight == Backlight::On);
    jumpTo(m_stickAnim, options.open ? OPEN_DEG : 0);
    for (auto *a : {&m_nightAnim, &m_backlightAnim})
        connect(a, &QVariantAnimation::valueChanged, this, qOverload<>(&QWidget::update));
    // 큰 화면에서 소리가 밀리지 않도록 스틱이 지나가는 곳만 다시 그린다
    connect(&m_stickAnim, &QVariantAnimation::valueChanged, this,
            [this] { update(canvasTransform().mapRect(STICK_SWEEP).toAlignedRect()); });

    m_shown = digits();
    m_frameTimer.setTimerType(Qt::PreciseTimer);
    connect(&m_frameTimer, &QTimer::timeout, this, &SlateWidget::updateDigits);
    m_frameTimer.start(16);
    connect(&m_themeTimer, &QTimer::timeout, this, &SlateWidget::updateTheme);
    m_themeTimer.start(1000);
}

bool SlateWidget::wantsNight()
{
    return m_options.theme == Theme::Auto ? m_sun.isNight() : m_options.theme == Theme::Night;
}

void SlateWidget::updateTheme()
{
    if (m_date != QDate::currentDate()) {
        m_date = QDate::currentDate();
        buildLayers();
        update();
    }
    const bool night = wantsNight();
    if (night == m_night)
        return;
    m_night = night;
    slideTo(m_nightAnim, night, 400, cssEase());
    if (m_options.backlight == Backlight::Auto)
        slideTo(m_backlightAnim, night, 350, cssEase());
}

void SlateWidget::freezeAt(int msOfDay)
{
    m_frozenMs = msOfDay;
    updateDigits();
}

void SlateWidget::playExit()
{
    if (m_options.open)
        return clap();
    slideTo(m_stickAnim, OPEN_DEG, OPEN_MS, QEasingCurve::OutCubic);
    connect(&m_stickAnim, &QVariantAnimation::finished, this, &SlateWidget::clap, Qt::SingleShotConnection);
}

void SlateWidget::clap()
{
    slideTo(m_stickAnim, 0, CLOSE_MS, QEasingCurve::InQuad);
    QTimer::singleShot(CLOSE_MS - SOUND_LEAD_MS, Qt::PreciseTimer, this, &SlateWidget::clapSound);
    connect(&m_stickAnim, &QVariantAnimation::finished, this, [this] {
        freezeAt(msOfDayNow());
        QTimer::singleShot(HOLD_MS, this, &SlateWidget::finished);
    }, Qt::SingleShotConnection);
}

std::array<int, 8> SlateWidget::digits() const
{
    const Tc tc = computeTc(m_frozenMs.value_or(msOfDayNow()), FPS_MODES[m_options.fpsIndex]);
    return {tc.h / 10, tc.h % 10, tc.m / 10, tc.m % 10, tc.s / 10, tc.s % 10, tc.f / 10, tc.f % 10};
}

void SlateWidget::updateDigits()
{
    const auto next = digits();
    for (int i = 0; i < 8; ++i)
        if (next[i] != m_shown[i])
            update(digitRect(i));
    m_shown = next;
}

QTransform SlateWidget::canvasTransform() const
{
    const double scale = std::min(width() / CANVAS_W, height() / CANVAS_H);
    return QTransform::fromTranslate((width() - CANVAS_W * scale) / 2, (height() - CANVAS_H * scale) / 2)
        .scale(scale, scale);
}

QRect SlateWidget::digitRect(int i) const
{
    return canvasTransform().mapRect(QRectF(DIGIT_X[i], DIGIT_Y, DIGIT_W, DIGIT_H)).toAlignedRect().adjusted(-1, -1, 1, 1);
}

QStringList markerFamilies()
{
    static const QStringList families = [] {
        QStringList names;
        for (const char *f : {":/fonts/PermanentMarker-Regular.ttf", ":/fonts/NanumPenScript-Regular.ttf"})
            names += QFontDatabase::applicationFontFamilies(QFontDatabase::addApplicationFont(f)).value(0);
        return names;
    }();
    return families;
}

void SlateWidget::resizeEvent(QResizeEvent *) { buildLayers(); }

void SlateWidget::drawText(QPainter &p, const QRectF &box, int size, const QString &text) const
{
    QFont font;
    font.setFamilies(markerFamilies());
    font.setPixelSize(size);
    font.setHintingPreference(QFont::PreferNoHinting);
    p.save();
    p.setClipRect(box);
    p.setFont(font);
    p.setPen(INK);
    // 원본 입력란처럼 칸보다 긴 글은 앞부분부터 보인다
    const bool fits = p.fontMetrics().horizontalAdvance(text) <= box.width();
    p.drawText(box, Qt::AlignVCenter | Qt::TextSingleLine | (fits ? Qt::AlignHCenter : Qt::AlignLeft), text);
    p.restore();
}

void SlateWidget::buildLayers()
{
    const double dpr = devicePixelRatioF();
    const auto layer = [&](auto draw) {
        QPixmap pm(size() * dpr);
        pm.setDevicePixelRatio(dpr);
        pm.fill(Qt::transparent);
        QPainter p(&pm);
        p.setRenderHint(QPainter::Antialiasing);
        p.setTransform(canvasTransform(), true);
        draw(p);
        return pm;
    };
    if (size().isEmpty())
        return;
    for (int night = 0; night < 2; ++night) {
        m_under[night] = layer([&](QPainter &p) { for (const Art &a : UNDER) drawSvg(p, themeDir(night), a); });
        m_over[night] = layer([&](QPainter &p) { for (const Art &a : OVER) drawSvg(p, themeDir(night), a); });
    }
    m_ink = layer([&](QPainter &p) {
        p.setPen(Qt::NoPen);
        p.setBrush(Qt::black);
        for (const QRectF &l : LINES)
            p.drawRoundedRect(l, 2, 2);
        for (const Art &a : LABELS)
            drawSvg(p, "common", a);
        const QString fps = FPS_MODES[m_options.fpsIndex].label;
        drawText(p, {254, 478, 92, 34}, fps.size() > 6 ? 19 : 24, fps);
        for (int i = 0; i < FIELD_COUNT; ++i) {
            const FieldDef &f = FIELD_DEFS[i];
            drawText(p, {f.x, f.y, f.w, f.h}, f.size, m_options.fields[i]);
        }
        drawText(p, {901, 858, 142, 34}, 22, m_date.toString("yyyy.MM.dd"));
        p.fillRect(BEZEL, Qt::black);
    });
}

void SlateWidget::paintEvent(QPaintEvent *event)
{
    const double night = m_nightAnim.currentValue().toDouble();
    const double lit = m_backlightAnim.currentValue().toDouble();
    const QTransform canvas = canvasTransform();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    // 숫자만 바뀐 프레임은 검은 베젤 위에 숫자만 다시 그린다
    if (canvas.mapRect(BEZEL).contains(event->rect())) {
        p.fillRect(event->rect(), Qt::black);
    } else {
        const auto blend = [&](auto draw) {
            for (int i = 0; i < 2; ++i) {
                p.setOpacity(i ? night : 1 - night);
                if (p.opacity() > 0)
                    draw(i);
            }
            p.setOpacity(1);
        };
        p.fillRect(rect(), mix(STAGE[0], STAGE[1], night));
        blend([&](int i) { p.drawPixmap(0, 0, m_under[i]); });
        p.save();
        p.setTransform(canvas, true);
        p.translate(HINGE);
        p.rotate(m_stickAnim.currentValue().toDouble());
        p.translate(-HINGE);
        blend([&](int i) { drawSvg(p, themeDir(i), {"sticks-top-closed", STICK_TOP}); });
        p.restore();
        blend([&](int i) { p.drawPixmap(0, 0, m_over[i]); });
        p.save();
        p.setTransform(canvas, true);
        p.setPen(Qt::NoPen);
        p.setBrush(mix(mix(BACKLIGHT_OFF[0], BACKLIGHT_ON[0], lit), mix(BACKLIGHT_OFF[1], BACKLIGHT_ON[1], lit), night));
        p.drawRoundedRect(BACKLIGHT, 10, 10);
        p.restore();
        p.drawPixmap(0, 0, m_ink);
    }

    p.setTransform(canvas, true);
    p.setPen(Qt::NoPen);
    for (int i = 0; i < 8; ++i) {
        if (!event->region().intersects(digitRect(i)))
            continue;
        p.save();
        p.translate(DIGIT_X[i], DIGIT_Y);
        const QByteArrayView active = DIGIT_SEGMENTS[m_shown[i]];
        for (int s = 0; s < 7; ++s) {
            p.setBrush(active.contains(char('a' + s)) ? LED_ON : LED_OFF);
            p.drawPolygon(SEGMENTS[s]);
        }
        p.setBrush(i % 2 ? LED_ON : LED_OFF); // 그룹 구분 도트만 켠다 (H H. M M. S S. F F.)
        p.drawEllipse(QPointF(64.3269, 92.5333), 4.86655, 4.86655);
        p.restore();
    }
}
