#pragma once
#include <QList>
#include <QNetworkAccessManager>
#include <QObject>
#include <functional>
#include <optional>

struct GeoPoint {
    double latitude, longitude;
};

struct SunSchedule {
    struct Day {
        qint64 riseMs, setMs;
    };
    QList<Day> days;
    bool isNightAt(qint64 epochMs) const;
    bool endedBy(qint64 epochMs) const { return epochMs >= days.last().setMs; }
};

std::optional<GeoPoint> parseGeo(const QByteArray &json);
std::optional<SunSchedule> parseSun(const QByteArray &json);
bool isNightHour(int hour);

// 접속 위치의 일출·일몰로 주간/야간을 정한다. 조회에 실패하면 07~19시를 주간으로 본다.
class SunTheme : public QObject
{
    Q_OBJECT
public:
    explicit SunTheme(QObject *parent = nullptr);
    bool isNight(); // 받아 둔 일정이 끝났으면 다시 받기도 한다

private:
    void fetch();
    void get(const QString &url, std::function<void(const QByteArray &)> done);
    void fetchSun(const GeoPoint &p);

    QNetworkAccessManager m_net;
    std::optional<SunSchedule> m_sun;
    qint64 m_lastFetchMs = 0;
};
