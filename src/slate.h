#pragma once
#include "options.h"
#include "suntheme.h"
#include "timecode.h"
#include <QDate>
#include <QPixmap>
#include <QTimer>
#include <QVariantAnimation>
#include <QWidget>
#include <optional>

QStringList markerFamilies(); // 내장 손글씨 글꼴: 영문, 한글 순

// 원본의 1440x1024 캔버스를 비율 유지로 맞춰 그리는 슬레이트
class SlateWidget : public QWidget
{
    Q_OBJECT
public:
    explicit SlateWidget(const Options &options, QWidget *parent = nullptr);
    void freezeAt(int msOfDay);
    void playExit(); // 열기 → 클랩 → 정지. clapSound()와 finished()를 차례로 보낸다

signals:
    void clapSound(); // 소리를 재생할 때
    void finished();

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    bool wantsNight();
    void updateTheme();
    void updateDigits();
    void clap();
    void buildLayers();
    void drawText(QPainter &p, const QRectF &box, int size, const QString &text) const;
    QTransform canvasTransform() const;
    QRect digitRect(int index) const;
    std::array<int, 8> digits() const;

    Options m_options;
    SunTheme m_sun;
    QTimer m_frameTimer, m_themeTimer;
    QVariantAnimation m_nightAnim, m_backlightAnim, m_stickAnim;
    bool m_night;
    std::optional<int> m_frozenMs;
    std::array<int, 8> m_shown;
    QDate m_date;
    // 고정된 그림을 미리 그려 둔 것 ([0]=주간, [1]=야간). 숫자만 매 프레임 다시 그린다
    QPixmap m_under[2], m_over[2], m_ink;
};
