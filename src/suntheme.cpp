#include "suntheme.h"
#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <algorithm>

constexpr qint64 RETRY_MS = 10 * 60 * 1000;
constexpr qint64 STALE_MS = 8 * 60 * 60 * 1000;

bool isNightHour(int hour) { return hour < 7 || hour >= 19; }

bool SunSchedule::isNightAt(qint64 t) const
{
    return std::none_of(days.begin(), days.end(),
                        [t](const Day &d) { return t >= d.riseMs && t < d.setMs; });
}

std::optional<GeoPoint> parseGeo(const QByteArray &json)
{
    const QJsonObject o = QJsonDocument::fromJson(json).object();
    // geojs.io는 좌표를 문자열로 준다
    bool okLat, okLon;
    const double lat = o["latitude"].toVariant().toDouble(&okLat);
    const double lon = o["longitude"].toVariant().toDouble(&okLon);
    if (!okLat || !okLon)
        return std::nullopt;
    return GeoPoint{lat, lon};
}

std::optional<SunSchedule> parseSun(const QByteArray &json)
{
    const QJsonObject daily = QJsonDocument::fromJson(json).object()["daily"].toObject();
    const QJsonArray rise = daily["sunrise"].toArray(), set = daily["sunset"].toArray();
    if (rise.isEmpty() || rise.size() != set.size())
        return std::nullopt;
    SunSchedule sun;
    for (int i = 0; i < rise.size(); ++i) {
        if (!rise[i].isDouble() || !set[i].isDouble())
            return std::nullopt;
        sun.days.append({rise[i].toInteger() * 1000, set[i].toInteger() * 1000});
    }
    return sun;
}

SunTheme::SunTheme(QObject *parent) : QObject(parent) { m_net.setTransferTimeout(5000); }

bool SunTheme::isNight()
{
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if ((!m_sun || m_sun->endedBy(now)) && now - m_lastFetchMs > RETRY_MS)
        fetch();
    // 마지막 일몰 뒤 오래 갱신하지 못했으면 다음 일출을 알 수 없으므로 시각 규칙을 쓴다
    if (!m_sun || now - m_sun->days.last().setMs > STALE_MS)
        return isNightHour(QTime::currentTime().hour());
    return m_sun->isNightAt(now);
}

void SunTheme::get(const QString &url, std::function<void(const QByteArray &)> done)
{
    QNetworkReply *reply = m_net.get(QNetworkRequest(QUrl(url)));
    connect(reply, &QNetworkReply::finished, this, [reply, done] {
        done(reply->error() == QNetworkReply::NoError ? reply->readAll() : QByteArray());
        reply->deleteLater();
    });
}

void SunTheme::fetch()
{
    m_lastFetchMs = QDateTime::currentMSecsSinceEpoch();
    get("https://tc-slate.pages.dev/api/geo", [this](const QByteArray &body) {
        if (const auto p = parseGeo(body))
            return fetchSun(*p);
        get("https://get.geojs.io/v1/ip/geo.json", [this](const QByteArray &body) {
            if (const auto p = parseGeo(body))
                fetchSun(*p);
        });
    });
}

void SunTheme::fetchSun(const GeoPoint &p)
{
    get(QString("https://api.open-meteo.com/v1/forecast?latitude=%1&longitude=%2"
                "&daily=sunrise,sunset&forecast_days=2&timeformat=unixtime&timezone=auto")
            .arg(p.latitude).arg(p.longitude),
        [this](const QByteArray &body) {
            if (const auto sun = parseSun(body))
                m_sun = sun;
        });
}
