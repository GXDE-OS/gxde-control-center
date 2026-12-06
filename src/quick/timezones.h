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

#ifndef TIMEZONES_H
#define TIMEZONES_H

#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

namespace dcc {
namespace quick {

// Time zone data for the date and time pages: places on the world map,
// local names and search, like the old TimezoneMap.
class Timezones : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit Timezones(QObject *parent = nullptr);

    // All zones with a place on the map: zone, x and y from 0 to 1.
    Q_INVOKABLE QVariantList mapZones();
    // Zones near a point of a map of the given size. Never empty.
    Q_INVOKABLE QStringList nearest(qreal x, qreal y, qreal width, qreal height);
    Q_INVOKABLE QVariantMap position(const QString &zone);
    Q_INVOKABLE QString localName(const QString &zone) const;
    Q_INVOKABLE QString currentZone() const;
    // Zone ids and local names that contain the text.
    Q_INVOKABLE QVariantList search(const QString &text, int limit = 20);
    // Zone id from a zone id or a local name, or empty.
    Q_INVOKABLE QString findZone(const QString &text);

private:
    void load();

    bool m_loaded;
    QVariantList m_zones;
    QStringList m_ids;
    QStringList m_names;
};

} // namespace quick
} // namespace dcc

#endif // TIMEZONES_H
