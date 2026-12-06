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

#include "nightcolor.h"

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusReply>
#include <QDBusServiceWatcher>
#include <QDBusVariant>
#include <QFile>
#include <QHash>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTimer>

using namespace dcc::display;

namespace {
const QString FlakeService = QStringLiteral("top.gxde.Wlcom.NightMode");
const QString FlakePath = QStringLiteral("/top/gxde/Wlcom/NightMode");
const QString FlakeInterface = QStringLiteral("top.gxde.Wlcom.NightMode");

const QString KWinService = QStringLiteral("org.kde.KWin");
const QString KWinPath = QStringLiteral("/ColorCorrect");
const QString KWinInterface = QStringLiteral("org.kde.kwin.ColorCorrect");

const QString KWinConfig = QStringLiteral("deepin-kwinrc");
const QString KWinGroup = QStringLiteral("NightColor");

typedef QHash<QString, QByteArrayList> ConfigChanges;

QString kwinConfigPath()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
        + QLatin1Char('/') + KWinConfig;
}

QDBusMessage call(const QString &service, const QString &path, const QString &interface,
                  const QString &method, const QVariantList &args = {})
{
    QDBusMessage message = QDBusMessage::createMethodCall(service, path, interface, method);
    message.setArguments(args);
    return QDBusConnection::sessionBus().call(message, QDBus::Block, 1000);
}

bool kwinNightColorAvailable()
{
    const QDBusMessage reply = call(KWinService, KWinPath,
                                    QStringLiteral("org.freedesktop.DBus.Properties"),
                                    QStringLiteral("Get"),
                                    { KWinInterface, QStringLiteral("available") });
    if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().isEmpty())
        return false;
    return reply.arguments().first().value<QDBusVariant>().variant().toBool();
}

// Set some keys of one group in a KConfig file and keep the rest as it is.
// KConfig files are simple INI files, but QSettings would rewrite the
// whole file in its own way.
bool writeConfigGroup(const QString &path, const QString &group,
                      const QList<QPair<QString, QString>> &values)
{
    QStringList lines;
    QFile file(path);
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        lines = QString::fromUtf8(file.readAll()).split(QLatin1Char('\n'));
        file.close();
        // The last line break gives an empty last line.
        if (!lines.isEmpty() && lines.last().isEmpty())
            lines.removeLast();
    }

    const QString header = QLatin1Char('[') + group + QLatin1Char(']');
    int start = -1;
    for (int i = 0; i < lines.size(); ++i) {
        if (lines.at(i).trimmed() == header) {
            start = i;
            break;
        }
    }

    if (start < 0) {
        if (!lines.isEmpty() && !lines.last().trimmed().isEmpty())
            lines << QString();
        lines << header;
        start = lines.size() - 1;
    }

    // The group ends at the next group, or at the blank lines before it.
    int end = start + 1;
    while (end < lines.size() && !lines.at(end).trimmed().startsWith(QLatin1Char('[')))
        ++end;
    int insertAt = end;
    while (insertAt > start + 1 && lines.at(insertAt - 1).trimmed().isEmpty())
        --insertAt;

    for (const auto &value : values) {
        const QString line = value.first + QLatin1Char('=') + value.second;
        bool found = false;
        for (int i = start + 1; i < insertAt; ++i) {
            const QString key = lines.at(i).section(QLatin1Char('='), 0, 0).trimmed();
            if (key == value.first) {
                lines[i] = line;
                found = true;
                break;
            }
        }
        if (!found)
            lines.insert(insertAt++, line);
    }

    QSaveFile out(path);
    if (!out.open(QIODevice::WriteOnly | QIODevice::Text))
        return false;
    out.write(lines.join(QLatin1Char('\n')).toUtf8());
    out.write("\n");
    return out.commit();
}

// What KConfig sends after a write with KConfig::Notify. KConfigWatcher in
// KWin then reads the file again. The path is the file name, with '-' made
// '_' as D-Bus paths can not have it.
void notifyConfigChanged(const QString &config, const QString &group, const QByteArrayList &keys)
{
    QString path = QLatin1Char('/') + config;
    path.replace(QLatin1Char('-'), QLatin1Char('_'));

    QDBusMessage message = QDBusMessage::createSignal(path, QStringLiteral("org.kde.kconfig.notify"),
                                                      QStringLiteral("ConfigChanged"));
    ConfigChanges changes;
    changes.insert(group, keys);
    message << QVariant::fromValue(changes);
    QDBusConnection::sessionBus().send(message);
}
}

NightColor::NightColor(QObject *parent)
    : QObject(parent)
    , m_writeTimer(new QTimer(this))
{
    // Both, like KConfig: without the list type the hash is not sent.
    qDBusRegisterMetaType<QByteArrayList>();
    qDBusRegisterMetaType<ConfigChanges>();

    m_writeTimer->setSingleShot(true);
    m_writeTimer->setInterval(150);
    connect(m_writeTimer, &QTimer::timeout, this, &NightColor::writeKWinConfig);

    QDBusConnection bus = QDBusConnection::sessionBus();
    bus.connect(FlakeService, FlakePath, FlakeInterface, QStringLiteral("Changed"),
                this, SLOT(onFlakeChanged(bool, uint)));
    bus.connect(KWinService, KWinPath, QStringLiteral("org.freedesktop.DBus.Properties"),
                QStringLiteral("PropertiesChanged"), this, SLOT(onKWinChanged()));

    // The window manager may start after us or restart.
    auto *watcher = new QDBusServiceWatcher(this);
    watcher->setConnection(bus);
    watcher->addWatchedService(FlakeService);
    watcher->addWatchedService(KWinService);
    connect(watcher, &QDBusServiceWatcher::serviceOwnerChanged, this, &NightColor::refresh);

    refresh();
}

NightColor::Backend NightColor::findBackend() const
{
    QDBusConnectionInterface *bus = QDBusConnection::sessionBus().interface();
    if (!bus)
        return None;
    // FlakeWM also owns org.kde.KWin for other things, so ask it first.
    if (bus->isServiceRegistered(FlakeService))
        return Flake;
    if (bus->isServiceRegistered(KWinService) && kwinNightColorAvailable())
        return KWin;
    return None;
}

void NightColor::setBackend(Backend backend)
{
    const bool wasAvailable = available();
    m_backend = backend;
    if (available() != wasAvailable)
        Q_EMIT availableChanged(available());
}

void NightColor::refresh()
{
    setBackend(findBackend());

    if (m_backend == Flake) {
        const QDBusMessage enabled = call(FlakeService, FlakePath, FlakeInterface,
                                          QStringLiteral("GetEnabled"));
        const QDBusMessage temperature = call(FlakeService, FlakePath, FlakeInterface,
                                              QStringLiteral("GetTemperature"));
        if (enabled.type() == QDBusMessage::ReplyMessage && !enabled.arguments().isEmpty()
            && temperature.type() == QDBusMessage::ReplyMessage && !temperature.arguments().isEmpty()) {
            setState(enabled.arguments().first().toBool(), temperature.arguments().first().toInt());
        }
    } else if (m_backend == KWin) {
        readKWinConfig();
    }
}

void NightColor::setState(bool enabled, int temperature)
{
    temperature = qBound(minTemperature(), temperature, maxTemperature());
    if (m_enabled != enabled) {
        m_enabled = enabled;
        Q_EMIT enabledChanged(enabled);
    }
    if (m_temperature != temperature) {
        m_temperature = temperature;
        Q_EMIT temperatureChanged(temperature);
    }
}

void NightColor::setEnabled(bool enabled)
{
    if (m_backend == Flake) {
        const QDBusMessage reply = call(FlakeService, FlakePath, FlakeInterface,
                                        QStringLiteral("SetEnabled"), { enabled });
        if (reply.type() != QDBusMessage::ReplyMessage) {
            refresh();
            return;
        }
        setState(enabled, m_temperature);
    } else if (m_backend == KWin) {
        setState(enabled, m_temperature);
        m_writeTimer->stop();
        writeKWinConfig();
    }
}

void NightColor::setTemperature(int temperature)
{
    temperature = qBound(minTemperature(), temperature, maxTemperature());
    if (m_backend == Flake) {
        const QDBusMessage reply = call(FlakeService, FlakePath, FlakeInterface,
                                        QStringLiteral("SetTemperature"),
                                        { QVariant::fromValue(uint(temperature)) });
        if (reply.type() != QDBusMessage::ReplyMessage) {
            refresh();
            return;
        }
        setState(m_enabled, temperature);
    } else if (m_backend == KWin) {
        setState(m_enabled, temperature);
        m_writeTimer->start();
    }
}

void NightColor::onFlakeChanged(bool enabled, uint temperature)
{
    if (m_backend == Flake)
        setState(enabled, int(temperature));
}

void NightColor::onKWinChanged()
{
    // Our own write is still waiting: the file is older than the slider.
    if (m_backend == KWin && !m_writeTimer->isActive())
        readKWinConfig();
}

void NightColor::readKWinConfig()
{
    bool active = false;
    int temperature = 4500;

    QFile file(kwinConfigPath());
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        const QString header = QLatin1Char('[') + KWinGroup + QLatin1Char(']');
        bool inGroup = false;
        while (!file.atEnd()) {
            const QString line = QString::fromUtf8(file.readLine()).trimmed();
            if (line.startsWith(QLatin1Char('['))) {
                inGroup = line == header;
                continue;
            }
            if (!inGroup)
                continue;
            const QString key = line.section(QLatin1Char('='), 0, 0).trimmed();
            const QString value = line.section(QLatin1Char('='), 1).trimmed();
            if (key == QLatin1String("Active"))
                active = value == QLatin1String("true");
            else if (key == QLatin1String("NightTemperature"))
                temperature = value.toInt();
        }
    }

    setState(active, temperature);
}

void NightColor::writeKWinConfig()
{
    // Constant: the same color all day, like FlakeWM. The other modes need
    // a location or times that GXDE does not set.
    const QList<QPair<QString, QString>> values {
        { QStringLiteral("Active"), m_enabled ? QStringLiteral("true") : QStringLiteral("false") },
        { QStringLiteral("Mode"), QStringLiteral("Constant") },
        { QStringLiteral("NightTemperature"), QString::number(m_temperature) },
    };
    if (!writeConfigGroup(kwinConfigPath(), KWinGroup, values)) {
        qWarning("Failed to write %s", qPrintable(kwinConfigPath()));
        return;
    }
    notifyConfigChanged(KWinConfig, KWinGroup, { "Active", "Mode", "NightTemperature" });
}
