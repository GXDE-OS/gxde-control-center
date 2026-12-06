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

#include "dbuscaller.h"

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>

namespace dcc {
namespace quick {

namespace {
QVariant toDBusType(const QVariant &value, QChar type)
{
    switch (type.unicode()) {
    case 'b': return value.toBool();
    case 'i': return value.toInt();
    case 'u': return QVariant::fromValue(value.toUInt());
    case 'x': return QVariant::fromValue(value.toLongLong());
    case 't': return QVariant::fromValue(value.toULongLong());
    case 'd': return value.toDouble();
    case 's': return value.toString();
    default: return value;
    }
}
}

DBusCaller::DBusCaller(QObject *parent)
    : QObject(parent)
{
}

QVariantMap DBusCaller::call(const QString &service, const QString &path, const QString &interface,
                             const QString &method, const QVariantList &args, const QString &types) const
{
    QDBusMessage message = QDBusMessage::createMethodCall(service, path, interface, method);
    QVariantList dbusArgs;
    for (int i = 0; i < args.size(); ++i)
        dbusArgs << (i < types.size() ? toDBusType(args.at(i), types.at(i)) : args.at(i));
    message.setArguments(dbusArgs);

    const QDBusMessage reply = QDBusConnection::sessionBus().call(message, QDBus::Block);
    const bool ok = reply.type() == QDBusMessage::ReplyMessage;
    return {
        { "ok", ok },
        { "values", ok ? reply.arguments() : QVariantList() },
        { "error", ok ? QString() : reply.errorMessage() },
    };
}

bool DBusCaller::serviceAvailable(const QString &service) const
{
    QDBusConnectionInterface *bus = QDBusConnection::sessionBus().interface();
    if (!bus)
        return false;
    return bus->isServiceRegistered(service).value()
            || bus->activatableServiceNames().value().contains(service);
}

} // namespace quick
} // namespace dcc
