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

#include "personalizationmodule.h"
#include "personalizationwidget.h"
#include "personalizationmodel.h"
#include "personalizationwork.h"
#include "module/themewidget/themewidget.h"
#include "module/fontswidget/fontswidget.h"
#include "module/fontswidget/fontlistwidget.h"
#include "module/videowallpaper/videowallpaper.h"
#include "module/gxwm/gxwmwidget.h"
#include "module/gxdm/gxdmwidget.h"
#include "module/gxlock/gxlockwidget.h"
#include "module/themewidget/cursorthemepage.h"

#include <QCoreApplication>
#include <QGuiApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QProcess>
#include <QProcessEnvironment>

using namespace dcc;
using namespace dcc::personalization;

PersonalizationModule::PersonalizationModule(FrameProxyInterface *frame, QObject *parent)
    : QObject(parent),
      ModuleInterface(frame),
      m_personalizationWidget(nullptr),
      m_model(nullptr),
      m_work(nullptr)
{
}

void PersonalizationModule::initialize()
{
    m_model  = new PersonalizationModel;
    m_work = new PersonalizationWork(m_model);

    m_model->moveToThread(qApp->thread());
    m_work->moveToThread(qApp->thread());

}

void PersonalizationModule::moduleActive()
{
    m_work->active();
}

void PersonalizationModule::moduleDeactive()
{
    m_work->deactive();
}

void PersonalizationModule::reset()
{

}

ModuleWidget *PersonalizationModule::moduleWidget()
{
    if (!m_personalizationWidget) {
        m_personalizationWidget = new PersonalizationWidget;
        m_personalizationWidget->setModel(m_model);
        connect(m_personalizationWidget, &PersonalizationWidget::showThemeWidget, this, &PersonalizationModule::showThemeWidget);
        connect(m_personalizationWidget, &PersonalizationWidget::showFontsWidget, this, &PersonalizationModule::showFontsWidget);
        connect(m_personalizationWidget, &PersonalizationWidget::showWallpaperChooserWidget, this, &PersonalizationModule::showWallpaperChooser);
        connect(m_personalizationWidget, &PersonalizationWidget::showVideoWallpaperWidget, this, &PersonalizationModule::showVideoWallpaperWidget);
        connect(m_personalizationWidget, &PersonalizationWidget::showGxwmWidget, this, &PersonalizationModule::showGxwmWidget);
        connect(m_personalizationWidget, &PersonalizationWidget::showDisplayManagerWidget, this, &PersonalizationModule::showDisplayManagerWidget);
        connect(m_personalizationWidget, &PersonalizationWidget::showLockScreenWidget, this, &PersonalizationModule::showLockScreenWidget);
        connect(m_personalizationWidget, &PersonalizationWidget::requestSwitchWM, m_work, &PersonalizationWork::switchWM);
        connect(m_personalizationWidget, &PersonalizationWidget::requestSetOpacity, m_work, &PersonalizationWork::setOpacity);
        connect(m_personalizationWidget, &PersonalizationWidget::requestSetTopPanel, m_work, &PersonalizationWork::setTopPanel);
        connect(m_personalizationWidget, &PersonalizationWidget::requestSetTopPanelGlobalMenu, m_work, &PersonalizationWork::setTopPanelGlobalMenu);
        connect(m_personalizationWidget, &PersonalizationWidget::requestSetBottomPanel, m_work, &PersonalizationWork::setBottomPanel);
        connect(m_personalizationWidget, &PersonalizationWidget::requestSet20Launcher, m_work, &PersonalizationWork::set20Launcher);
        connect(m_personalizationWidget, &PersonalizationWidget::requestSetHideDDEDock, m_work, &PersonalizationWork::setHideDDEDock);
        connect(m_personalizationWidget, &PersonalizationWidget::requestSetDockUseMacMode, m_work, &PersonalizationWork::setDockUseMacMode);
        connect(m_personalizationWidget, &PersonalizationWidget::requestSetSizeMode, m_work, &PersonalizationWork::setSizeMode);
    }
    return m_personalizationWidget;
}

const QString PersonalizationModule::name() const
{
    return QStringLiteral("personalization");
}

void PersonalizationModule::showThemeWidget()
{
    m_work->refreshTheme();

    ThemeWidget *themeWidget = new ThemeWidget;

    themeWidget->setModel(m_model);
    connect(themeWidget, &ThemeWidget::requestSetDefault, m_work, &PersonalizationWork::setDefault);

    m_frameProxy->pushWidget(this, themeWidget);
}

void PersonalizationModule::showFontsWidget()
{
    m_work->refreshFont();

    FontsWidget *fontsWidget = new FontsWidget;
    fontsWidget->setModel(m_model);
    connect(fontsWidget, &FontsWidget::showStandardFont, this, &PersonalizationModule::showStanardFontsListWidget);
    connect(fontsWidget, &FontsWidget::showMonoFont,    this, &PersonalizationModule::showMonoFontsListWidget);
    connect(fontsWidget, &FontsWidget::requestSetFontSize, m_work, &PersonalizationWork::setFontSize);

    m_frameProxy->pushWidget(this, fontsWidget);
}

void PersonalizationModule::showWallpaperChooser()
{
    QProcess process;
    process.setProgram(QStringLiteral("gxde-wallpaper-chooser"));

    // Control Center uses LayerShellQt for its panel surface on Wayland.
    // Do not leak that shell integration into a normal standalone window:
    // otherwise the chooser and its titlebar menu can be created as layer
    // surfaces and the compositor expands them to the whole output.
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    environment.remove(QStringLiteral("QT_WAYLAND_SHELL_INTEGRATION"));
    environment.insert(QStringLiteral("QT_QPA_PLATFORM"),
                       QGuiApplication::platformName().contains(QStringLiteral("wayland"), Qt::CaseInsensitive)
                           ? QStringLiteral("wayland")
                           : QStringLiteral("dxcb;xcb;dwayland;wayland"));
    process.setProcessEnvironment(environment);

    if (!process.startDetached()) {
        qWarning("Failed to start gxde-wallpaper-chooser");
    }
}

void PersonalizationModule::showVideoWallpaperWidget()
{
    VideoWallpaper *videoWallpaperWidget = new VideoWallpaper;
    videoWallpaperWidget->setModel(m_model);
    m_frameProxy->pushWidget(this, videoWallpaperWidget);
}

void PersonalizationModule::showGxwmWidget()
{
    GxwmWidget *gxwmWidget = new GxwmWidget;
    connect(gxwmWidget, &GxwmWidget::requestShowBlurSettings, this,
        &PersonalizationModule::showBlurSettingsWindow);
    m_frameProxy->pushWidget(this, gxwmWidget);
}

void PersonalizationModule::showDisplayManagerWidget()
{
    GxdmWidget *gxdmWidget = new GxdmWidget;
    connect(gxdmWidget, &GxdmWidget::requestFrameKeepAutoHide, this,
            &PersonalizationModule::onSetFrameAutoHide);
    connect(gxdmWidget, &GxdmWidget::requestShowCursorThemes, this,
            &PersonalizationModule::showGreeterCursorThemes);
    m_frameProxy->pushWidget(this, gxdmWidget);
}

void PersonalizationModule::showLockScreenWidget()
{
    GxlockWidget *gxlockWidget = new GxlockWidget;
    connect(gxlockWidget, &GxlockWidget::requestFrameKeepAutoHide, this,
            &PersonalizationModule::onSetFrameAutoHide);
    connect(gxlockWidget, &GxlockWidget::requestShowCursorThemes, this,
            &PersonalizationModule::showLockCursorThemes);
    m_frameProxy->pushWidget(this, gxlockWidget);
}

void PersonalizationModule::showBlurSettingsWindow()
{
    const QString executable = QDir(QCoreApplication::applicationDirPath())
        .filePath(QStringLiteral("gxde-blur-settings"));

    QProcess process;
    process.setProgram(executable);
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    environment.remove(QStringLiteral("QT_WAYLAND_SHELL_INTEGRATION"));
    process.setProcessEnvironment(environment);
    if (!process.startDetached()) {
        qWarning("Failed to start %s", qPrintable(executable));
    }
}

void PersonalizationModule::showGreeterCursorThemes()
{
    // 鼠标指针网格复用个性化主题页的数据源，先刷新列表
    m_work->refreshTheme();

    CursorThemePage *cursorThemes = new CursorThemePage(
        tr("Welcome screen mouse cursor (global)"),
        GxdmWidget::createInterface(), m_model->getMouseModel());
    m_frameProxy->pushWidget(this, cursorThemes);
}

void PersonalizationModule::showLockCursorThemes()
{
    m_work->refreshTheme();

    CursorThemePage *cursorThemes = new CursorThemePage(
        tr("Lock screen mouse cursor (global)"),
        GxlockWidget::createInterface(), m_model->getMouseModel());
    m_frameProxy->pushWidget(this, cursorThemes);
}

void PersonalizationModule::onSetFrameAutoHide(const bool autoHide)
{
    m_frameProxy->setFrameAutoHide(this, autoHide);
}

void PersonalizationModule::showStanardFontsListWidget()
{
    FontListWidget *StandardFontList = new FontListWidget(tr("Standard Font"));
    StandardFontList->setModel(m_model->getStandFontModel());
    connect(StandardFontList, &FontListWidget::requestSetDefault, m_work, &PersonalizationWork::setDefault);

    m_frameProxy->pushWidget(this, StandardFontList);
}

void PersonalizationModule::showMonoFontsListWidget()
{
    FontListWidget *MonoFontList = new FontListWidget(tr("Monospaced Font"));
    MonoFontList->setModel(m_model->getMonoFontModel());
    connect(MonoFontList, &FontListWidget::requestSetDefault, m_work, &PersonalizationWork::setDefault);

    m_frameProxy->pushWidget(this, MonoFontList);
}

PersonalizationModule::~PersonalizationModule()
{
    m_model->deleteLater();
    m_work->deleteLater();
}

void PersonalizationModule::contentPopped(ContentWidget *const w)
{
    w->deleteLater();
}
