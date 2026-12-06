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

#ifndef NIGHTCOLOR_H
#define NIGHTCOLOR_H

#include <QObject>

class QTimer;

namespace dcc {
namespace display {

// Night mode of the window manager: a warmer screen color.
// On Wayland FlakeWM does it (top.gxde.Wlcom.NightMode). On X11 Deepin KWin
// does it: it has no setter on D-Bus, so we write [NightColor] in
// deepin-kwinrc and tell it to read the file again, like KConfig does.
class NightColor : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool available READ available NOTIFY availableChanged)
    Q_PROPERTY(bool enabled READ enabled NOTIFY enabledChanged)
    Q_PROPERTY(int temperature READ temperature NOTIFY temperatureChanged)
    Q_PROPERTY(int minTemperature READ minTemperature CONSTANT)
    Q_PROPERTY(int maxTemperature READ maxTemperature CONSTANT)

public:
    explicit NightColor(QObject *parent = nullptr);

    bool available() const { return m_backend != None; }
    bool enabled() const { return m_enabled; }
    int temperature() const { return m_temperature; }
    // Same limits in FlakeWM and KWin. 6500 K is the normal color.
    int minTemperature() const { return 1000; }
    int maxTemperature() const { return 6500; }

    Q_INVOKABLE void setEnabled(bool enabled);
    // Called often while a slider moves. KWin gets the last value a moment
    // later, so the file is not written on every step.
    Q_INVOKABLE void setTemperature(int temperature);
    // Find the backend and read its state again.
    Q_INVOKABLE void refresh();

Q_SIGNALS:
    void availableChanged(bool available);
    void enabledChanged(bool enabled);
    void temperatureChanged(int temperature);

private Q_SLOTS:
    void onFlakeChanged(bool enabled, uint temperature);
    void onKWinChanged();

private:
    enum Backend { None, Flake, KWin };

    Backend findBackend() const;
    void setBackend(Backend backend);
    void setState(bool enabled, int temperature);
    void readKWinConfig();
    void writeKWinConfig();

    Backend m_backend = None;
    bool m_enabled = false;
    int m_temperature = 4500;
    QTimer *m_writeTimer;
};

} // namespace display
} // namespace dcc

#endif // NIGHTCOLOR_H
