// SPDX-License-Identifier: GPL-3.0-or-later
#include "panelbacklight.h"

#include <QCoreApplication>
#include <QDir>
#include <QRegularExpression>
#include <QSocketNotifier>
#include <unistd.h>

namespace {
int readNumber(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return -1;
    bool ok = false;
    const int value = file.readAll().trimmed().toInt(&ok);
    return ok ? value : -1;
}

bool writeNumber(const QString &path, int value)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::ExistingOnly | QIODevice::Unbuffered))
        return false;
    const QByteArray text = QByteArray::number(value) + '\n';
    return file.write(text) == text.size();
}
} // namespace

namespace GxdeScreen {

PanelBacklight::PanelBacklight(const QString &root, QObject *parent)
    : QObject(parent), m_root(root)
{
}

PanelBacklight *PanelBacklight::instance()
{
    static auto *panel = new PanelBacklight(QStringLiteral("/sys/class/backlight"), qApp);
    return panel;
}

bool PanelBacklight::isInternal(const QString &name)
{
    static const QRegularExpression internal(QStringLiteral("^(eDP|LVDS|DSI)-?[0-9]+(-[0-9]+)*$"));
    return internal.match(name).hasMatch();
}

void PanelBacklight::update(QList<Output> &outputs)
{
    Output *panel = nullptr;
    for (auto &item : outputs) {
        if (!isInternal(item.name))
            continue;
        if (panel) {
            panel = nullptr; // Multiple panels cannot be mapped by connector type alone.
            break;
        }
        panel = &item;
    }

    const QDir root(m_root);
    const auto devices = root.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    if (panel && panel->enabled && devices.size() == 1) {
        const QString device = root.filePath(devices.first());
        const QString path = device + "/brightness";
        const int maximum = readNumber(device + "/max_brightness");
        const int raw = readNumber(path);
        if (maximum > 0 && raw >= 0 && raw <= maximum && QFileInfo(path).isWritable()) {
            if (m_output != panel->name || m_device != device)
                m_percent = -1;
            m_output = panel->name;
            m_maximum = maximum;
            m_software = panel->brightness;
            watch(device);
            publish(raw);
            panel->brightness = m_percent;
            return;
        }
    }
    m_output.clear();
    watch({});
}

void PanelBacklight::watch(const QString &device)
{
    if (device == m_device && (device.isEmpty() || (m_notifier && m_notifier->isEnabled())))
        return;
    delete m_notifier;
    m_notifier = nullptr;
    m_events.close();
    m_device = device;
    if (device.isEmpty())
        return;

    // sysfs signals POLLPRI on actual_brightness. A normal read notifier
    // would wake up continuously. Acknowledge each event with a read at 0.
    m_events.setFileName(device + "/actual_brightness");
    char buffer[64];
    if (!m_events.open(QIODevice::ReadOnly | QIODevice::Unbuffered) ||
        pread(m_events.handle(), buffer, sizeof(buffer), 0) <= 0)
        return;
    m_notifier = new QSocketNotifier(m_events.handle(), QSocketNotifier::Exception, this);
    connect(m_notifier, &QSocketNotifier::activated, this, [this] {
        char buffer[64];
        if (pread(m_events.handle(), buffer, sizeof(buffer), 0) <= 0) {
            m_notifier->setEnabled(false);
            return;
        }
        refresh();
    });
}

void PanelBacklight::refresh()
{
    publish(readNumber(m_device + "/brightness"));
}

void PanelBacklight::publish(int raw)
{
    if (m_output.isEmpty() || raw < 0 || raw > m_maximum)
        return;
    const int percent = qRound(100.0 * raw / m_maximum);
    if (percent != m_percent) {
        m_percent = percent;
        Q_EMIT brightnessChanged(m_output, percent);
    }
}

bool PanelBacklight::setPercent(int percent, const std::function<bool()> &resetSoftware)
{
    if (m_output.isEmpty() || percent < 0 || percent > 100)
        return false;
    const QString path = m_device + "/brightness";
    const int old = readNumber(path);
    if (old < 0 || old > m_maximum)
        return false;
    const int raw = qMax(1, qRound(m_maximum * (percent / 100.0)));
    if (raw != old && !writeNumber(path, raw))
        return false;
    // Migrate an old software dimmer on explicit input only. Opening the
    // panel must not change the screen. Never reset gamma or night colour.
    if (m_software != 100 && !resetSoftware()) {
        if (raw != old && readNumber(path) == raw)
            writeNumber(path, old);
        refresh();
        return false;
    }
    m_software = 100;
    refresh();
    return true;
}

} // namespace GxdeScreen
