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

#ifndef PERSONALIZATIONMODEL_H
#define PERSONALIZATIONMODEL_H

#include <QObject>
#include <QDebug>

#define PERSONALIZATION_DESTINATION "com.gxde.daemon.personalization"
#define PERSONALIZATION_PATH "/com/gxde/daemon/personalization"
#define PERSONALIZATION_INTERFACE "com.gxde.daemon.personalization"

namespace dcc
{
namespace personalization
{
class ThemeModel;
class FontModel;
class FontSizeModel;
class PersonalizationModel : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QObject *windowModel READ windowModelObject CONSTANT)
    Q_PROPERTY(QObject *iconModel READ iconModelObject CONSTANT)
    Q_PROPERTY(QObject *mouseModel READ mouseModelObject CONSTANT)
    Q_PROPERTY(QObject *standFontModel READ standFontModelObject CONSTANT)
    Q_PROPERTY(QObject *monoFontModel READ monoFontModelObject CONSTANT)
    Q_PROPERTY(QObject *fontSizeModel READ fontSizeModelObject CONSTANT)
    Q_PROPERTY(bool is3DWm READ is3DWm NOTIFY wmChanged)
    Q_PROPERTY(int opacityLevel READ opacityLevel NOTIFY onOpacityChanged)
    friend class MouseWorker;
public:
    QObject *windowModelObject() const;
    QObject *iconModelObject() const;
    QObject *mouseModelObject() const;
    QObject *standFontModelObject() const;
    QObject *monoFontModelObject() const;
    QObject *fontSizeModelObject() const;
    int opacityLevel() const { return m_opacity.first; }

    explicit PersonalizationModel(QObject *parent = 0);
    ~PersonalizationModel();
    inline ThemeModel    *getWindowModel()    const {return m_windowModel;}
    inline ThemeModel    *getIconModel()      const {return m_iconModel;}
    inline ThemeModel    *getMouseModel()     const {return m_mouseModel;}
    inline FontModel     *getStandFontModel() const {return m_standFontModel;}
    inline FontModel     *getMonoFontModel()  const {return m_monoFontModel;}
    inline FontSizeModel *getFontSizeModel()  const {return m_fontSizeModel;}
    void setIs3DWm(const bool is3d);
    void setTopPanel(const bool isTopPanel);
    void setTopPanelGlobalMenu(const bool value);
    void setBottomPanel(const bool value);
    void set20Launcher(const bool value);
    void setHideDDEDock(const bool value);
    void setSizeMode(const bool value);
    void setDockUseMacMode(bool option);
    static void setWindowRadius(const int radius);
    bool is3DWm() const;
    Q_INVOKABLE bool isOpenTopPanel() const;
    Q_INVOKABLE bool isOpenTopPanelGlobalMenu() const;
    Q_INVOKABLE bool isOpenBottomPanel() const;
    Q_INVOKABLE bool isInstallTopPanel() const;
    Q_INVOKABLE bool isInstallBottomPanel() const;
    Q_INVOKABLE bool isInstallVideoWallpaper() const;
    Q_INVOKABLE bool isInstallWallpaperChooser() const;
    Q_INVOKABLE bool isInstall20Launcher() const;
    Q_INVOKABLE bool isWayland() const;
    Q_INVOKABLE bool isUse20Launcher() const;
    Q_INVOKABLE bool isHideDDEDock() const;
    Q_INVOKABLE bool isSizeMode() const;
    Q_INVOKABLE bool isDockUseMacMode() const;
    static int windowRadius();
    // Non-static versions for QML.
    Q_INVOKABLE int radius() const { return windowRadius(); }
    Q_INVOKABLE void setRadius(int radius) { setWindowRadius(radius); }

    inline std::pair<int, double> opacity() const { return m_opacity; }
    void setOpacity(std::pair<int, double> opacity);

Q_SIGNALS:
    void wmChanged(const bool is3d);
    void onOpacityChanged(std::pair<int, double> opacity);

private:
    ThemeModel    *m_windowModel;
    ThemeModel    *m_iconModel;
    ThemeModel    *m_mouseModel;
    FontModel     *m_standFontModel;
    FontModel     *m_monoFontModel;
    FontSizeModel *m_fontSizeModel;
    bool m_is3DWm;
    std::pair<int, double> m_opacity;
};
}
}
#endif // PERSONALIZATIONMODEL_H
