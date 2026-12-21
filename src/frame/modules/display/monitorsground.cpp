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

#include "monitorsground.h"
#include "monitorproxywidget.h"
#include "displaymodel.h"
#include "monitor.h"

#include <QPainter>
#include <QDebug>

using namespace dcc::display;

const int MARGIN_W = 20;
const int MARGIN_H = 10;
const double VIEW_WIDTH = 400.;
const double VIEW_HEIGHT = 200.;

MonitorsGround::MonitorsGround(QWidget *parent)
    : QFrame(parent),

      m_refershTimer(new QTimer(this))
{
    m_refershTimer->setInterval(100);
    m_refershTimer->setSingleShot(true);

    connect(m_refershTimer, &QTimer::timeout, this, &MonitorsGround::resetMonitorsView);

    setFixedSize(VIEW_WIDTH + MARGIN_W * 2, VIEW_HEIGHT + MARGIN_H * 2);
#ifdef QT_DEBUG
//    setStyleSheet("background-color: cyan;");
#endif
}

MonitorsGround::~MonitorsGround()
{
    qDeleteAll(m_monitors.keys());
}

void MonitorsGround::setDisplayModel(DisplayModel *model)
{
    m_model = model;
    m_viewPortWidth = model->screenWidth();
    m_viewPortHeight = model->screenHeight();

    for (auto mon : model->monitorList())
    {
        MonitorProxyWidget *pw = new MonitorProxyWidget(mon, this);
        m_monitors[pw] = mon;

        connect(pw, &MonitorProxyWidget::requestApplyMove, this, &MonitorsGround::monitorMoved);
        connect(pw, &MonitorProxyWidget::requestMonitorPress, this, &MonitorsGround::requestMonitorPress);
        connect(pw, &MonitorProxyWidget::requestMonitorRelease, this, &MonitorsGround::requestMonitorRelease);
        connect(mon, &Monitor::geometryChanged, m_refershTimer, static_cast<void (QTimer::*)()>(&QTimer::start));
        connect(model, &DisplayModel::primaryScreenChanged, pw, static_cast<void (MonitorProxyWidget::*)()>(&MonitorProxyWidget::update), Qt::QueuedConnection);
    }

    QTimer::singleShot(1, this, &MonitorsGround::resetMonitorsView);
}

void MonitorsGround::resetMonitorsView()
{
    qDebug() << Q_FUNC_INFO;

    if (m_monitors.isEmpty() || !m_model)
        return;

    reloadViewPortSize();
    if (m_viewPortWidth <= 0 || m_viewPortHeight <= 0)
        return;

    for (auto pw : m_monitors.keys())
        adjust(pw);

    m_model->setIsMerge(m_model->monitorsIsIntersect());

}

void MonitorsGround::monitorMoved(MonitorProxyWidget *pw)
{
    qDebug() << Q_FUNC_INFO << pw->name();

    const double scale = screenScale();
    const int offsetX = VIEW_WIDTH / 2 - (m_viewPortWidth * scale) / 2 + MARGIN_W;
    const int offsetY = VIEW_HEIGHT / 2 - (m_viewPortHeight * scale) / 2 + MARGIN_H;

    pw->setMovedX(m_origin.x() + qRound((pw->pos().x() - offsetX) / scale));
    pw->setMovedY(m_origin.y() + qRound((pw->pos().y() - offsetY) / scale));

    // ensure screens is 贴合但不相交
    ensureWidgetPerfect(pw);

    // clear global offset
    int minX = INT_MAX;
    int minY = INT_MAX;
    for (auto w : m_monitors.keys())
    {
        minX = std::min(minX, w->x());
        minY = std::min(minY, w->y());
    }
    for (auto w : m_monitors.keys())
    {
        w->setMovedX(w->x() - minX);
        w->setMovedY(w->y() - minY);
    }

    applySettings();
    QTimer::singleShot(100, this, &MonitorsGround::resetMonitorsView);
}

void MonitorsGround::adjust(MonitorProxyWidget *pw)
{
    qDebug() << "adjust" << pw->name();

    const double scale = screenScale();

    const int offsetX = VIEW_WIDTH / 2 - (m_viewPortWidth * scale) / 2 + MARGIN_W;
    const int offsetY = VIEW_HEIGHT / 2 - (m_viewPortHeight * scale) / 2 + MARGIN_H;

    const int w = scale * pw->w();
    const int h = scale * pw->h();
    const int x = scale * (pw->x() - m_origin.x());
    const int y = scale * (pw->y() - m_origin.y());

    pw->setGeometry(x + offsetX, y + offsetY, w, h);
    pw->update();
}

void MonitorsGround::ensureWidgetPerfect(MonitorProxyWidget *pw)
{
    qDebug() << Q_FUNC_INFO << pw->name();

    // Snap to the nearest free edge, considering every other output.
    const QPoint requested(pw->x(), pw->y());
    QPoint best = requested;
    int distance = INT_MAX;
    for (auto it = m_monitors.cbegin(); it != m_monitors.cend(); ++it) {
        auto *other = it.key();
        if (other == pw)
            continue;
        const int x = qBound(other->x() - pw->w() + 1, pw->x(), other->x() + other->w() - 1);
        const int y = qBound(other->y() - pw->h() + 1, pw->y(), other->y() + other->h() - 1);
        for (const QPoint &candidate : {QPoint(other->x() - pw->w(), y), QPoint(other->x() + other->w(), y),
                                       QPoint(x, other->y() - pw->h()), QPoint(x, other->y() + other->h())}) {
            const int delta = (candidate - requested).manhattanLength();
            if (delta >= distance)
                continue;
            const QRect moved(candidate, QSize(pw->w(), pw->h()));
            bool clear = true;
            for (auto check = m_monitors.cbegin(); check != m_monitors.cend(); ++check) {
                const auto *screen = check.key();
                if (screen != pw && moved.intersects(QRect(screen->x(), screen->y(), screen->w(), screen->h()))) {
                    clear = false;
                    break;
                }
            }
            if (clear) {
                distance = delta;
                best = candidate;
            }
        }
    }
    pw->setMovedX(best.x());
    pw->setMovedY(best.y());
}

void MonitorsGround::reloadViewPortSize()
{
    QRect bounds;
    for (auto it = m_monitors.cbegin(); it != m_monitors.cend(); ++it) {
        const auto *pw = it.key();
        bounds |= QRect(pw->x(), pw->y(), pw->w(), pw->h());
    }
    m_origin = bounds.topLeft();
    m_viewPortWidth = bounds.width();
    m_viewPortHeight = bounds.height();
}

void MonitorsGround::applySettings()
{
    for (auto it(m_monitors.cbegin()); it != m_monitors.cend(); ++it)
        Q_EMIT requestApplySettings(it.value(), it.key()->x(), it.key()->y());
}

double MonitorsGround::screenScale() const
{
    if (m_viewPortWidth <= 0 || m_viewPortHeight <= 0)
        return 1.0;

    const double scaleW = VIEW_WIDTH / m_viewPortWidth;
    const double scaleH = VIEW_HEIGHT / m_viewPortHeight;

    return std::min(scaleW, scaleH);
}
