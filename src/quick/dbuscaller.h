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

#ifndef DBUSCALLER_H
#define DBUSCALLER_H

#include <QObject>
#include <QtQml/qqmlregistration.h>
#include <QVariantList>
#include <QVariantMap>

namespace dcc {
namespace quick {

// Plain D-Bus calls for pages that talk to a service themselves, like the
// window manager and lock screen pages did.
class DBusCaller : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(DBus)
    QML_SINGLETON

public:
    explicit DBusCaller(QObject *parent = nullptr);

    // Blocking call on the session bus. Returns { ok, values, error }.
    // types gives the D-Bus type of each argument, like "sb" or "u",
    // because JS numbers are always double.
    Q_INVOKABLE QVariantMap call(const QString &service, const QString &path,
                                 const QString &interface, const QString &method,
                                 const QVariantList &args = {}, const QString &types = {}) const;
    // Name is on the bus, or the bus can start it.
    Q_INVOKABLE bool serviceAvailable(const QString &service) const;
};

} // namespace quick
} // namespace dcc

#endif // DBUSCALLER_H
