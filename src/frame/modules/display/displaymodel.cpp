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

#include "displaymodel.h"
#include "wayland/gxdescreen.h"

using namespace dcc;
using namespace dcc::display;

const QString DisplayModel::DDE_Display_Config = "_dde_display_config_private";

bool contains(const QList<Resolution> &container, const Resolution &item)
{
    for (auto r : container)
        if (r.width() == item.width() && r.height() == item.height())
            return true;

    return false;
}

DisplayModel::DisplayModel(QObject *parent)
    : QObject(parent)
    , m_uiScale(1)
    , m_redshiftSetting(false)
    , m_allowEnableMultiScaleRatio(false)
    , m_isMerged(false)
{
    connect(this, &DisplayModel::screenWidthChanged, this, &DisplayModel::resolutionTextChanged);
    connect(this, &DisplayModel::screenHeightChanged, this, &DisplayModel::resolutionTextChanged);
    connect(this, &DisplayModel::monitorListChanged, this, &DisplayModel::resolutionTextChanged);

}

const QList<Resolution> DisplayModel::monitorsSameModeList() const
{
    Q_ASSERT(m_monitors.size() > 1);

    QList<Resolution> resultList = m_monitors.first()->modeList();
    for (int i(1); i != m_monitors.size(); ++i)
    {
        const QList<Resolution> originList = m_monitors[i]->modeList();
        QList<Resolution> filteredList;

        for (auto r : resultList)
            if (contains(originList, r))
                filteredList.append(r);
        resultList = filteredList;
    }

    return resultList;
}

Monitor *DisplayModel::primaryMonitor() const
{
    Monitor *first = nullptr;
    for (auto *mon : m_monitors) {
        if (!mon->enabled())
            continue;
        if (mon->name() == m_primary)
            return mon;
        if (!first)
            first = mon;
    }
    return first;
}

bool DisplayModel::monitorsIsIntersect() const
{
    const Monitor *first = nullptr;
    int active = 0;
    for (auto *mon : m_monitors) {
        if (!mon->enabled())
            continue;
        if (mon->rect().isEmpty() || (first && first->rect().topLeft() != mon->rect().topLeft()))
            return false;
        first = mon;
        ++active;
    }
    return active > 1;
}

void DisplayModel::setScreenRate(const int r)
{
    if (m_screenRate != r)
    {
        m_screenRate = r;
        Q_EMIT screenRateChanged(m_screenRate);
    }
}

void DisplayModel::setScreenHeight(const int h)
{
    if (m_screenHeight != h)
    {
        m_screenHeight = h;
        Q_EMIT screenHeightChanged(m_screenHeight);
    }
}

void DisplayModel::setScreenWidth(const int w)
{
    if (m_screenWidth != w)
    {
        m_screenWidth = w;
        Q_EMIT screenWidthChanged(m_screenWidth);
    }
}

void DisplayModel::setDisplayMode(const int mode)
{
    if (m_mode != mode)
    {
        m_mode = mode;
        Q_EMIT displayModeChanged(m_mode);
    }
}

void DisplayModel::setUIScale(const double scale)
{
    if (m_uiScale != scale)
    {
        m_uiScale = scale;
        Q_EMIT uiScaleChanged(m_uiScale);
    }
}

void DisplayModel::setMinimumBrightnessScale(const double scale)
{
    if (m_minimumBrightnessScale != scale)
    {
        m_minimumBrightnessScale = scale;
        Q_EMIT minimumBrightnessScaleChanged(m_minimumBrightnessScale);
    }
}

void DisplayModel::setPrimary(const QString &primary)
{
    if (m_primary != primary)
    {
        m_primary = primary;
        Q_EMIT primaryScreenChanged(m_primary);
    }
}

void DisplayModel::setCurrentConfig(const QString &config)
{
    if (m_currentConfig != config)
    {
        m_currentConfig = config;
        Q_EMIT currentConfigChanged(m_currentConfig);
    }
}

void DisplayModel::setConfigList(const QStringList &configList)
{
    if (m_configList != configList)
    {
        m_configList = configList;
        Q_EMIT configListChanged(m_configList);
    }
}

void DisplayModel::monitorAdded(Monitor *mon)
{
    m_monitors.append(mon);
    connect(mon, &Monitor::currentModeChanged, this, &DisplayModel::resolutionTextChanged);
    connect(mon, &Monitor::geometryChanged, this, &DisplayModel::resolutionTextChanged);

    Q_EMIT monitorListChanged();
}

void DisplayModel::monitorRemoved(Monitor *mon)
{
    m_monitors.removeOne(mon);

    Q_EMIT monitorListChanged();
}

void DisplayModel::setLastConfig(const std::pair<int, QString> &lastConfig)
{
    m_lastConfig = lastConfig;
}

void DisplayModel::setBrightnessMap(const BrightnessMap &brightnessMap)
{
    if (brightnessMap == m_brightnessMap) return;

    m_brightnessMap = brightnessMap;
}

void DisplayModel::setRedshiftSetting(bool redshiftSetting)
{
    if (m_redshiftSetting == redshiftSetting) return;

    m_redshiftSetting = redshiftSetting;

    Q_EMIT redshiftSettingChanged(redshiftSetting);
}

bool DisplayModel::redshiftIsValid() const
{
    return m_redshiftIsValid;
}

void DisplayModel::setRedshiftIsValid(bool redshiftIsValid)
{
    if (m_redshiftIsValid == redshiftIsValid)
        return;

    m_redshiftIsValid = redshiftIsValid;

    Q_EMIT redshiftVaildChanged(redshiftIsValid);
}

bool DisplayModel::isNightMode() const
{
    return m_isNightMode;
}

void DisplayModel::setIsNightMode(bool isNightMode)
{
    if (m_isNightMode == isNightMode)
        return;

    m_isNightMode = isNightMode;

    Q_EMIT nightModeChanged(isNightMode);
}

void DisplayModel::setAllowEnableMultiScaleRatio(bool allowEnableMultiScaleRatio) {
    if (m_allowEnableMultiScaleRatio == allowEnableMultiScaleRatio) return;

    m_allowEnableMultiScaleRatio = allowEnableMultiScaleRatio;
    Q_EMIT allowEnableMultiScaleRatioChanged(m_allowEnableMultiScaleRatio);
}

void DisplayModel::setIsMerge(bool isMerge) {
    if (m_isMerged == isMerge) return;

    m_isMerged = isMerge;
}

namespace dcc {
namespace display {

QVariantList DisplayModel::monitorObjects() const
{
    QVariantList list;
    for (Monitor *mon : m_monitors)
        list << QVariant::fromValue<QObject *>(mon);
    return list;
}

// Same as DisplayWidget::onScreenSizeChanged().
QString DisplayModel::resolutionText() const
{
    int width = m_screenWidth;
    int height = m_screenHeight;
    if (m_monitors.size() == 1) {
        const Monitor *monitor = m_monitors.first();
        bool found = false;
        for (const GxdeScreen::Output &output : GxdeScreen::outputs()) {
            if (output.name == monitor->name() && output.enabled) {
                width = output.width;
                height = output.height;
                found = true;
                break;
            }
        }
        if (!found && monitor->w() > 0 && monitor->h() > 0) {
            width = monitor->w();
            height = monitor->h();
        }
    }
    return QString("%1×%2").arg(width).arg(height);
}

}
}
