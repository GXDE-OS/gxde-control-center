/*
 * Copyright (C) 2026 CharOfString <charofstring.cc>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "timezones.h"

#include "modules/datetime/timezone_dialog/timezone.h"
#include "modules/datetime/timezone_dialog/timezone_map_util.h"

#include <QLocale>
#include <QTimeZone>

namespace dcc {
namespace quick {

namespace {

// Same as kDistanceThreshold in the old map: squared pixels.
const double DistanceThreshold = 100.0;

} // namespace

Timezones::Timezones(QObject *parent)
    : QObject(parent)
    , m_loaded(false)
{
}

void Timezones::load()
{
    if (m_loaded)
        return;

    m_loaded = true;
    const QString locale = QLocale::system().name();
    for (const installer::ZoneInfo &zone : installer::GetZoneInfoList()) {
        m_zones.append(QVariantMap {
            { "zone", zone.timezone },
            { "x", installer::ConvertLongitudeToX(zone.longitude) },
            { "y", installer::ConvertLatitudeToY(zone.latitude) },
        });
    }

    for (const QByteArray &id : QTimeZone::availableTimeZoneIds()) {
        m_ids.append(QString::fromLatin1(id));
        m_names.append(installer::GetLocalTimezoneName(m_ids.last(), locale));
    }
}

QVariantList Timezones::mapZones()
{
    load();
    return m_zones;
}

QStringList Timezones::nearest(qreal x, qreal y, qreal width, qreal height)
{
    load();

    QStringList zones;
    QString closest;
    double best = width * width + height * height;
    for (const QVariant &v : std::as_const(m_zones)) {
        const QVariantMap zone = v.toMap();
        const double dx = zone.value("x").toDouble() * width - x;
        const double dy = zone.value("y").toDouble() * height - y;
        const double distance = dx * dx + dy * dy;
        if (distance < best) {
            best = distance;
            closest = zone.value("zone").toString();
        }
        if (distance <= DistanceThreshold)
            zones.append(zone.value("zone").toString());
    }

    if (zones.isEmpty() && !closest.isEmpty())
        zones.append(closest);
    return zones;
}

QVariantMap Timezones::position(const QString &zone)
{
    load();
    for (const QVariant &v : std::as_const(m_zones)) {
        if (v.toMap().value("zone").toString() == zone)
            return v.toMap();
    }
    return QVariantMap();
}

QString Timezones::localName(const QString &zone) const
{
    // gettext gives the header of the translation file for an empty text.
    if (zone.isEmpty())
        return QString();
    return installer::GetLocalTimezoneName(zone, QLocale::system().name());
}

QString Timezones::currentZone() const
{
    return installer::GetCurrentTimezone();
}

QVariantList Timezones::search(const QString &text, int limit)
{
    load();

    QVariantList list;
    if (text.isEmpty())
        return list;

    for (int i = 0; i < m_ids.size() && list.size() < limit; ++i) {
        if (m_names.at(i).contains(text, Qt::CaseInsensitive)
                || m_ids.at(i).contains(text, Qt::CaseInsensitive)) {
            list.append(QVariantMap {
                { "zone", m_ids.at(i) },
                { "name", m_names.at(i) },
            });
        }
    }
    return list;
}

QString Timezones::findZone(const QString &text)
{
    load();

    const int byName = m_names.indexOf(text);
    if (byName >= 0)
        return m_ids.at(byName);
    return m_ids.contains(text) ? text : QString();
}

} // namespace quick
} // namespace dcc
