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

#ifndef PERSONALIZATIONWORK_H
#define PERSONALIZATIONWORK_H

#include "personalizationmodel.h"
#include <QObject>
#include <QDebug>
#include <QStringList>
#include <QMap>
#include <QString>
#include <QJsonObject>
#include <QVariantMap>
#include <QProcess>
#include <com_deepin_daemon_appearance.h>
#include <com_deepin_wmswitcher.h>

using Appearance = com::deepin::daemon::Appearance;
using WMSwitcher = com::deepin::WMSwitcher;

namespace dcc
{
namespace personalization
{
class ThemeModel;
class PersonalizationWork : public QObject
{
    Q_OBJECT
public:
    PersonalizationWork(PersonalizationModel *model, QObject *parent = 0);
    void active();
    void deactive();
    void onGetList();
    Q_INVOKABLE void refreshTheme();
    Q_INVOKABLE void refreshFont();

    // For QML: models hand over QObjects and ids, not json.
    Q_INVOKABLE void setDefaultTheme(QObject *themeModel, const QString &id);
    Q_INVOKABLE void setDefaultFont(QObject *fontModel, const QString &id);
    // Apps the old module started.
    Q_INVOKABLE void startWallpaperChooser() const;
    Q_INVOKABLE void startBlurSettings() const;
    // Which pages to show, like PersonalizationWidget did.
    Q_INVOKABLE bool blurAvailable() const;
    Q_INVOKABLE bool blurSettingsAvailable() const;
    Q_INVOKABLE QVariantMap blurOptions() const;
    Q_INVOKABLE bool setBlurStrength(int value);
    Q_INVOKABLE bool setBlurNoiseStrength(int value);
    Q_INVOKABLE bool resetBlurOptions();
    Q_INVOKABLE bool transparencyAvailable() const;
    Q_INVOKABLE bool transparencyEnabled() const;
    Q_INVOKABLE bool setTransparencyEnabled(bool enabled);
    Q_INVOKABLE bool gxwmAvailable() const;
    Q_INVOKABLE bool gxdmAvailable() const;
    Q_INVOKABLE bool gxlockAvailable() const;
    Q_INVOKABLE bool modernLockAvailable() const;

public Q_SLOTS:
    void setDefault(const QJsonObject &value);
    void setFontSize(const int value);
    void switchWM();
    void setOpacity(int opcaity);
    void setTopPanel(int value);
    void setTopPanelGlobalMenu(int value);
    void setBottomPanel(int value);
    void set20Launcher(int value);
    void setHideDDEDock(int value);
    void setSizeMode(int value);
    void setDockUseMacMode(int value);

private Q_SLOTS:
    void FontSizeChanged(const double value) const;
    void onGetFontFinished(QDBusPendingCallWatcher *w);
    void onGetThemeFinished(QDBusPendingCallWatcher *w);
    void onGetPicFinished(QDBusPendingCallWatcher *w);
    void onRefreshedChanged(const QString &type);
    void onToggleWM(const QString &wm);
    void onGetCurrentWMFinished(QDBusPendingCallWatcher *w);
    void setFontList(FontModel* model, const QString &type, const QString &list);

private:
    int sizeToSliderValue(const double value) const;
    double sliderValueToSize(const int value) const;
    double sliderValutToOpacity(const int value) const;
    QList<QJsonObject> converToList(const QString &type, const QJsonArray &array);
    void addList(ThemeModel *model, const QString &type, const QJsonArray &array);
    void refreshWMState();
    void refreshThemeByType(const QString &type);
    void refreshFontByType(const QString &type);
    void scanLocalFonts();
    void refreshFontSize();
    void syncGtkFontSize(double points);
    void updateFontList(FontModel *model, const QString &type, QList<QJsonObject> fonts);
    void refreshOpacity(double opacity);
    void refreshFontCache();
    void notifyFontCache(const QString &message);
    bool setBlurOption(const QString &option, int value) const;

    template<typename T>
    T toSliderValue(std::vector<T> list, T value);

private:
    PersonalizationModel *m_model;
    Appearance           *m_dbus;
    WMSwitcher *m_wmSwitcher;
    QMap<QString, ThemeModel*> m_themeModels;
    QMap<QString, FontModel*> m_fontModels;
    QProcess *m_fontScanProcess = nullptr;
    bool m_localFontsLoaded = false;
    QList<QJsonObject> m_localStandardFonts;
    QList<QJsonObject> m_serviceStandardFonts;
    QProcess *m_fontCacheProcess = nullptr;
    bool m_fontCacheRefreshPending = false;
    quint64 m_fontSizeRequest = 0;
};
}
}


#endif // PERSONALIZATIONWORK_H
