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

#include "displaymodule.h"
#include "widgets/contentwidget.h"
#include "displaywidget.h"
#include "resolutiondetailpage.h"
#include "monitorsettingdialog.h"
#include "rotatedialog.h"
#include "recognizedialog.h"
#include "displaymodel.h"
#include "displayworker.h"
#include "nightcolor.h"
#include "brightnesspage.h"
#include "scalingpage.h"
#include "customconfigpage.h"
#include "frame.h"
#include "vncremote.h"
#include "widgets/timeoutdialog.h"

#ifndef DCC_DISABLE_MIRACAST
#include "miracastsettings.h"
#include "miracastmodel.h"
#include "miracastworker.h"
#endif

#include <QApplication>
#include <QScreen>

using namespace dcc;
using namespace dcc::display;

namespace {

QScreen* screenForMonitor(Monitor* monitor) {
    if (monitor) {
        for (QScreen* screen : qApp->screens()) {
            if (screen->name() == monitor->name()) {
                return screen;
            }
        }
    }
    return qApp->primaryScreen();
}

}  // namespace

DisplayModule::DisplayModule(FrameProxyInterface *frame, QObject *parent)
    : QObject(parent),
      ModuleInterface(frame),
      m_displayModel(nullptr),
      m_displayWorker(nullptr),
      m_nightColor(nullptr),
      m_displayWidget(nullptr)
#ifndef DCC_DISABLE_MIRACAST
    ,
      m_miracastModel(nullptr),
      m_miracastWorker(nullptr)
#endif
{

}

DisplayModule::~DisplayModule()
{
    m_displayModel->deleteLater();
    m_displayWorker->deleteLater();
    if (m_nightColor)
        m_nightColor->deleteLater();

#ifndef DCC_DISABLE_MIRACAST
    m_miracastModel->deleteLater();
    m_miracastWorker->deleteLater();
#endif
}

void DisplayModule::showBrightnessPage()
{
    m_displayWorker->updateNightModeStatus();

    BrightnessPage *page = new BrightnessPage;

    page->setModel(m_displayModel);
    connect(page, &BrightnessPage::requestSetMonitorBrightness, m_displayWorker, &DisplayWorker::setMonitorBrightness);
    connect(page, &BrightnessPage::requestSetNightMode, m_displayWorker, &DisplayWorker::setNightMode);

    m_frameProxy->pushWidget(this, page);
}

void DisplayModule::showResolutionDetailPage()
{
    ResolutionDetailPage *page = new ResolutionDetailPage;

    page->setModel(m_displayModel);
    connect(page, &ResolutionDetailPage::requestSetResolution, this, &DisplayModule::onDetailPageRequestSetResolution);

    m_frameProxy->pushWidget(this, page);
}

void DisplayModule::showVNCRemotePage()
{
    VNCRemote *page = new VNCRemote();
    page->setModel(m_displayModel);
    m_frameProxy->pushWidget(this, page);
}

void DisplayModule::showScalingPage()
{
    ScalingPage *page = new ScalingPage;

    page->setModel(m_displayModel);
    connect(page, &ScalingPage::requestUiScaleChange, m_displayWorker, &DisplayWorker::setUiScale);
    connect(page, &ScalingPage::requestIndividualScaling, m_displayWorker, &DisplayWorker::setIndividualScaling);

    m_frameProxy->pushWidget(this, page);
}

void DisplayModule::initialize()
{
    m_displayModel = new DisplayModel;
    m_displayWorker = new DisplayWorker(m_displayModel);
    m_nightColor = new NightColor;

#ifndef DCC_DISABLE_MIRACAST
    m_miracastModel = new MiracastModel;
    m_miracastWorker = new MiracastWorker(m_miracastModel);
#endif
    m_displayModel->moveToThread(qApp->thread());
    m_displayWorker->moveToThread(qApp->thread());
    m_nightColor->moveToThread(qApp->thread());
#ifndef DCC_DISABLE_MIRACAST
    m_miracastModel->moveToThread(qApp->thread());
    m_miracastWorker->moveToThread(qApp->thread());
#endif
}

void DisplayModule::reset()
{

}

void DisplayModule::moduleActive()
{
#ifndef DCC_DISABLE_MIRACAST
    m_miracastWorker->active();
#endif

    m_displayWorker->active();
}

void DisplayModule::moduleDeactive()
{
#ifndef DCC_DISABLE_MIRACAST
    m_miracastWorker->deactive();
#endif
}

void DisplayModule::contentPopped(ContentWidget * const w)
{
    w->deleteLater();
}

const QString DisplayModule::name() const
{
    return QStringLiteral("display");
}

ModuleWidget *DisplayModule::moduleWidget()
{
    if (m_displayWidget)
        return m_displayWidget;

    m_displayWidget = new DisplayWidget;
    m_displayWidget->setModel(m_displayModel);
#ifndef DCC_DISABLE_MIRACAST
    m_displayWidget->setMiracastModel(m_miracastModel);
#endif
    connect(m_displayWidget, &DisplayWidget::requestNewConfig, m_displayWorker, &DisplayWorker::createConfig);
    connect(m_displayWidget, &DisplayWidget::requestDeleteConfig, m_displayWorker, &DisplayWorker::deleteConfig);
    connect(m_displayWidget, &DisplayWidget::requestSwitchConfig, m_displayWorker, &DisplayWorker::switchConfig);
    connect(m_displayWidget, &DisplayWidget::requestModifyConfig, this, &DisplayModule::showCustomSettings);
    connect(m_displayWidget, &DisplayWidget::requestModifyConfigName, m_displayWorker, &DisplayWorker::modifyConfigName);
    connect(m_displayWidget, &DisplayWidget::requestRecordCurrentState, m_displayWorker, &DisplayWorker::record);
    connect(m_displayWidget, &DisplayWidget::showResolutionPage, this, &DisplayModule::showResolutionDetailPage);
    connect(m_displayWidget, &DisplayWidget::showVNCRemotePage, this, &DisplayModule::showVNCRemotePage);
    connect(m_displayWidget, &DisplayWidget::showBrightnessPage, this, &DisplayModule::showBrightnessPage);
    connect(m_displayWidget, &DisplayWidget::showScalingPage, this, &DisplayModule::showScalingPage);
#ifndef DCC_DISABLE_MIRACAST
    connect(m_displayWidget, &DisplayWidget::requestMiracastConfigPage, this, &DisplayModule::showMiracastPage);
#endif
#ifndef DCC_DISABLE_ROTATE
    connect(m_displayWidget, &DisplayWidget::requestRotate, [=] { showRotate(m_displayModel->primaryMonitor()); });
#endif
    connect(m_displayWidget, &DisplayWidget::requestUiScaleChanged, m_displayWorker, &DisplayWorker::setUiScale);

    connect(m_displayWidget, &DisplayWidget::requestDuplicateMode, m_displayWorker, &DisplayWorker::duplicateMode);
    connect(m_displayWidget, &DisplayWidget::requestExtendMode, m_displayWorker, &DisplayWorker::extendMode);
    connect(m_displayWidget, &DisplayWidget::requestOnlyMonitor, m_displayWorker, &DisplayWorker::onlyMonitor);

    return m_displayWidget;
}

void DisplayModule::showCustomSettings()
{
    const int displayMode = m_displayModel->displayMode();
    if (!GxdeScreen::isAvailable() && displayMode != CUSTOM_MODE) {
        return;
    }

    if (m_displayModel->monitorList().isEmpty() ||
            !m_displayModel->primaryMonitor()) {
        qWarning() << "(Display) Init: Cannot open custom settings w/o"
            << "an available primary monitor, aborted!!";
        return;
    }

    // open all monitors
    for (auto mon : m_displayModel->monitorList())
        m_displayWorker->setMonitorEnable(mon, true);

    MonitorSettingDialog dialog(m_displayModel);

    m_frameProxy->setFrameAutoHide(this, false);

    connect(&dialog, &MonitorSettingDialog::requestMerge, m_displayWorker, &DisplayWorker::mergeScreens);
    connect(&dialog, &MonitorSettingDialog::requestSplit, m_displayWorker, &DisplayWorker::splitScreens);
    connect(&dialog, &MonitorSettingDialog::requestSetPrimary, m_displayWorker, &DisplayWorker::setPrimary);
//    connect(&dialog, &MonitorSettingDialog::requestSetMonitorBrightness, m_displayWorker, &DisplayWorker::setMonitorBrightness);
    connect(&dialog, &MonitorSettingDialog::requestSetMonitorPosition, m_displayWorker, &DisplayWorker::setMonitorPosition);
    connect(&dialog, &MonitorSettingDialog::requestSetMonitorResolution, this, &DisplayModule::onCustomPageRequestSetResolution);
    connect(&dialog, &MonitorSettingDialog::requestRecognize, this, &DisplayModule::showRecognize);
#ifndef DCC_DISABLE_ROTATE
    connect(&dialog, &MonitorSettingDialog::requestMonitorRotate, this, &DisplayModule::showRotate);
#endif
    connect(&dialog, &MonitorSettingDialog::requestApplySave, m_displayWorker, &DisplayWorker::saveChanges);

    if (dialog.exec() != QDialog::Accepted) {
        m_displayWorker->restore();
    }

    m_frameProxy->setFrameAutoHide(this, true);
}

void DisplayModule::showRecognize()
{
    RecognizeDialog dialog(m_displayModel);
    dialog.exec();
}
#ifndef DCC_DISABLE_ROTATE
void DisplayModule::showRotate(Monitor *mon)
{
    RotateDialog *dialog = nullptr;
    if (mon)
        dialog = new RotateDialog(mon);
    else
        dialog = new RotateDialog(m_displayModel);

    connect(dialog, &RotateDialog::requestRotate, m_displayWorker, &DisplayWorker::setMonitorRotate);
    connect(dialog, &RotateDialog::requestRotateAll, m_displayWorker, &DisplayWorker::setMonitorRotateAll);

    int retCode = dialog->exec();
    dialog->deleteLater();

    if (retCode == QDialog::DialogCode::Accepted) {
        // if monitor list size > 1 means the config file will be saved by MonitorSettingDialog
        if (m_displayModel->monitorList().size() == 1)
            m_displayWorker->saveChanges();
    } else {
        m_displayWorker->restore();
    }
}
#endif

#ifndef DCC_DISABLE_MIRACAST
void DisplayModule::showMiracastPage(const QDBusObjectPath &path)
{
    MiracastPage *miracast = new MiracastPage(tr("Wireless Screen Projection"));
    miracast->setModel(m_miracastModel->deviceModelByPath(path.path()));

    connect(miracast, &MiracastPage::requestDeviceEnable, m_miracastWorker, &MiracastWorker::setLinkEnable);
    connect(miracast, &MiracastPage::requestDeviceConnect, m_miracastWorker, &MiracastWorker::connectSink);
    connect(miracast, &MiracastPage::requestDeviceDisConnect, m_miracastWorker, &MiracastWorker::disconnectSink);
    connect(miracast, &MiracastPage::requestDeviceRefreshed, m_miracastWorker, &MiracastWorker::setLinkScannning);

    m_frameProxy->pushWidget(this, miracast);
}
#endif

void DisplayModule::onDetailPageRequestSetResolution(Monitor* mon, int mode,
        int width, int height, int refresh) {
    const DisplayWorker::OutputModeState previousOutput =
        m_displayWorker->currentOutputMode(mon);
    const int previousMode = m_displayWorker->currentMonitorModeId(mon);
    qInfo() << "(Display) Change: Resolution has been changed w/"
        << "output ->" << previousOutput.output
        << "| old ->" << previousOutput.width << previousOutput.height
        << previousOutput.refresh << "| target ->"
        << width << height << refresh << "| legacyMode ->" << mode;
    if (!m_displayWorker->setMonitorResolutionBySize(
            mon, mode, width, height, refresh)) {
        qWarning() << "(Display) Change: Failed to set output mode";
        return;
    }

    if (showTimeoutDialog(mon) == QDialog::Accepted) {
        m_displayWorker->saveChanges();
        return;
    }

    // Restore the wlcom snapshot directly instead of using dde daemon.
    if (!m_displayWorker->restoreOutputMode(mon, previousOutput))
        m_displayWorker->setMonitorResolution(mon, previousMode);
}

void DisplayModule::onCustomPageRequestSetResolution(Monitor* mon, int mode,
        int width, int height, int refresh) {
    const DisplayWorker::OutputModeState previousOutput =
        m_displayWorker->currentOutputMode(mon);
    const int previousMode = m_displayWorker->currentMonitorModeId(mon);
    if (!m_displayWorker->setMonitorResolutionBySize(
            mon, mode, width, height, refresh)) {
        return;
    }

    if (m_displayModel->isMerge()) {
        return;
    }

    if (showTimeoutDialog(mon) != QDialog::Accepted) {
        if (!m_displayWorker->restoreOutputMode(mon, previousOutput))
            m_displayWorker->setMonitorResolution(mon, previousMode);
    }
}

int DisplayModule::showTimeoutDialog(Monitor *mon)
{
    TimeoutDialog *timeoutDialog = new TimeoutDialog(15);
    timeoutDialog->setPlacementScreen(
        screenForMonitor(mon),
        mon && mon->isPrimary() ? FRAME_WIDTH : 0);

    // Keep the control-center layer visible behind its modal confirmation.
    m_frameProxy->setFrameAutoHide(this, false);

    connect(timeoutDialog, &TimeoutDialog::closed, timeoutDialog, &TimeoutDialog::deleteLater);

    const int result = timeoutDialog->exec();
    m_frameProxy->setFrameAutoHide(this, true);
    return result;
}

QVariantMap DisplayModule::qmlObjects()
{
    return {
        { "model", QVariant::fromValue<QObject *>(m_displayModel) },
        { "worker", QVariant::fromValue<QObject *>(m_displayWorker) },
        { "nightColor", QVariant::fromValue<QObject *>(m_nightColor) },
        { "module", QVariant::fromValue<QObject *>(this) },
#ifndef DCC_DISABLE_MIRACAST
        { "miracastModel", QVariant::fromValue<QObject *>(m_miracastModel) },
        { "miracastWorker", QVariant::fromValue<QObject *>(m_miracastWorker) },
#endif
    };
}

void DisplayModule::prepareQml()
{
    // A new config opens the custom dialog, like DisplayWidget did.
    connect(m_displayModel, &DisplayModel::configCreated, this,
            &DisplayModule::showCustomSettings, Qt::QueuedConnection);
}

// Same as the Custom Settings button of DisplayWidget.
void DisplayModule::openCustomSettings()
{
    m_displayWorker->record();
    if (GxdeScreen::isAvailable()) {
        showCustomSettings();
        return;
    }
    if (m_displayModel->displayMode() == CUSTOM_MODE
            && m_displayModel->config() == m_displayModel->DDE_Display_Config) {
        showCustomSettings();
    } else {
        m_displayWorker->createConfig(m_displayModel->DDE_Display_Config);
    }
}

void DisplayModule::openRotate()
{
#ifndef DCC_DISABLE_ROTATE
    showRotate(m_displayModel->primaryMonitor());
#endif
}

void DisplayModule::setResolution(int mode, int width, int height, int refresh)
{
    if (m_displayModel->monitorList().isEmpty())
        return;
    onDetailPageRequestSetResolution(m_displayModel->monitorList().first(),
                                     mode, width, height, refresh);
}
