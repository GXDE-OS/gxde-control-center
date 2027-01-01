/*
 * Copyright (C) 2011 ~ 2018 Deepin Technology Co., Ltd.
 *
 * Author:     sbw <sbw@sbw.so>
 *             kirigaya <kirigaya@mkacg.com>
 *             Hualet <mr.asianwang@gmail.com>
 *
 * Maintainer: sbw <sbw@sbw.so>
 *             kirigaya <kirigaya@mkacg.com>
 *             Hualet <mr.asianwang@gmail.com>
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

#ifndef DISPLAYWORKER_H
#define DISPLAYWORKER_H

#include "monitor.h"
#include "wayland/gxdescreen.h"

#include <QObject>
#include <QSet>
#include <QTimer>

#include <com_deepin_daemon_display.h>
#include <com_deepin_daemon_appearance.h>

#include <QGSettings>

using DisplayInter = com::deepin::daemon::Display;
using AppearanceInter = com::deepin::daemon::Appearance;

#define CUSTOM_MODE     0
#define MERGE_MODE      1
#define EXTEND_MODE     2
#define SINGLE_MODE     3

namespace dcc {

namespace display {

class DisplayModel;
class DisplayWorker : public QObject
{
    Q_OBJECT

public:
    struct OutputModeState {
        QString output;
        int width = 0;
        int height = 0;
        int refresh = 0;
        bool valid = false;
    };

    explicit DisplayWorker(DisplayModel *model, QObject *parent = 0);
    ~DisplayWorker();

    void active();
    bool usesGxdeOutputs() const { return m_isGxde; }
    int currentMonitorModeId(Monitor* monitor) const;
    OutputModeState currentOutputMode(Monitor* monitor) const;
    bool restoreOutputMode(Monitor* monitor, const OutputModeState& state);
    bool setMonitorResolutionBySize(Monitor* mon, int mode, int width,
        int height, int refresh);

    // For QML: monitors come as QObject.
    Q_INVOKABLE void setBrightnessFor(QObject *monitor, double brightness);
    // Per monitor, Wayland only. Night mode uses its own value while on.
    Q_INVOKABLE bool colorTemperatureAvailable() const;
    Q_INVOKABLE void setColorTemperatureFor(QObject *monitor, int kelvin);
    Q_INVOKABLE void setScalingFor(QObject *monitor, double scaling);
    // Modes of the active primary monitor: [{mode, width, height, refresh,
    // preferred, current}], like ResolutionDetailPage.
    Q_INVOKABLE QVariantList resolutionOptions() const;
    // Auto brightness from com.deepin.daemon.Power. Off when the
    // service is missing.
    Q_INVOKABLE bool hasAmbientLightSensor() const;
    Q_INVOKABLE bool ambientLightEnabled() const;
    Q_INVOKABLE void setAmbientLightEnabled(bool enabled);
    // VNC through x11vnc on X11 and wayvnc on Wayland, like VNCRemote.
    Q_INVOKABLE bool vncAvailable() const;
    Q_INVOKABLE QString vncBackendName() const;
    Q_INVOKABLE QString vncUserName() const;
    Q_INVOKABLE bool vncEnabled() const;
    Q_INVOKABLE void setVncEnabled(bool enabled);
    Q_INVOKABLE bool setVncPassword(const QString &password, const QString &repeat);
    Q_INVOKABLE void removeVncPassword();

public Q_SLOTS:
    void saveChanges();
    void discardChanges();
    void mergeScreens();
    void splitScreens();
    void duplicateMode();
    void extendMode();
    void onlyMonitor(const QString &monName);
    void createConfig(const QString &config);
    void switchConfig(const QString &config);
    void deleteConfig(const QString &config);
    void modifyConfigName(const QString &oldName, const QString &newName);
    void switchMode(const int mode, const QString &name = QString());
    void setPrimary(const int index);
    void setMonitorEnable(Monitor *mon, const bool enabled);
    void applyChanges();
#ifndef DCC_DISABLE_ROTATE
    void setMonitorRotateAll(const quint16 rotate);
    void setMonitorRotate(Monitor *mon, const quint16 rotate);
#endif
    void setMonitorResolution(Monitor *mon, const int mode);
    void setMonitorBrightness(Monitor *mon, const double brightness);
    void sendBrightness(const QString &name);
    void setMonitorPosition(Monitor *mon, const int x, const int y);
    void setUiScale(const double value);
    void setIndividualScaling(Monitor *m, const double scaling);
    void setNightMode(const bool nightmode);
    void updateNightModeStatus();
    void record(); // save mutilScreenConfig
    void restore(); // restore mutilScreenConfig

private Q_SLOTS:
    void onGSettingsChanged(const QString &key);
    void onMonitorListChanged(const QList<QDBusObjectPath> &mons);
    void onMonitorsBrightnessChanged(const BrightnessMap &brightness);
    void onModifyConfigNameFinished(QDBusPendingCallWatcher *w);
    void onGetScaleFinished(QDBusPendingCallWatcher *w);
    void onGetScreenScalesFinished(QDBusPendingCallWatcher *w);
    void onCreateConfigFinshed(QDBusPendingCallWatcher *w);

private:
//    void loadRotations(Monitor * const mon);
//    void loadRotationsFinished(Monitor * const mon, QDBusPendingCallWatcher *watcher);
//    void loadModes(Monitor * const mon);
//    void loadModesFinished(Monitor * const mon, QDBusPendingCallWatcher *watcher);
    void monitorAdded(const QString &path);
    void monitorRemoved(const QString &path);
    void refreshGxdeState();
    void syncCompositorMonitors(const QList<GxdeScreen::Output> &outputs);
    void removeCompositorMonitor(Monitor *mon);
    void applyGxdeLayout();
    bool restoreGxdeSnapshot();

private:
    DisplayModel *m_model;
    DisplayInter m_displayInter;
    QGSettings *m_dccSettings;
    AppearanceInter *m_appearanceInter;
    QMap<Monitor *, MonitorInter *> m_monitors;
    // Newest brightness per monitor that still waits to be sent.
    QMap<QString, double> m_pendingBrightness;
    // Monitors with a brightness call on the way.
    QSet<QString> m_brightnessCalls;
    // Outputs the compositor has but startdde does not list, like a
    // turned off laptop screen. startdde reads Xwayland, which only sees
    // outputs that are on.
    QList<Monitor *> m_compositorMonitors;
    bool m_isGxde;
    bool m_layoutUpdatePending = false;
    QTimer *m_gxdeRefreshTimer = nullptr;
    QList<GxdeScreen::Output> m_gxdeSnapshot;
};

} // namespace display

} // namespace dcc

#endif // DISPLAYWORKER_H
