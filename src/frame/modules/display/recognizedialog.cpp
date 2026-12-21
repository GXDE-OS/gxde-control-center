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

#include "recognizedialog.h"
#include "displaymodel.h"

#include <QPainterPath>
#include <QTimer>

using namespace dcc::display;

RecognizeDialog::RecognizeDialog(DisplayModel *model, QWidget *parent)
    : ScreenOverlay(parent)
{
    QStringList names;
    for (auto *monitor : model->monitorList()) {
        if (!monitor->enabled())
            continue;
        names.append(monitor->name());
        if (auto *screen = screenForMonitor(monitor))
            m_labels.insert(screen, monitor->name());
    }
    const bool mirrored = model->monitorsIsIntersect();
    for (auto *screen : QGuiApplication::screens()) {
        if (mirrored)
            m_labels.insert(screen, names.join('='));
        else if (!m_labels.contains(screen))
            m_labels.insert(screen, screen->name());
        cover(screen, false);
    }
    QTimer::singleShot(5000, this, &QDialog::accept);
}

void RecognizeDialog::paintOverlay(QPainter &painter, QWidget *surface)
{
    const QString name = m_labels.value(surface->screen());
    QFont font = surface->font();
    font.setPixelSize(qMax(1, surface->height() / 5));
    QPainterPath path;
    path.addText(0, 0, font, name);
    const QRectF bounds = path.boundingRect();
    if (bounds.isEmpty())
        return;
    const qreal scale = qMin(1.0, surface->width() * 0.9 / bounds.width());
    painter.setRenderHint(QPainter::Antialiasing);
    painter.translate(surface->rect().center());
    painter.scale(scale, scale);
    painter.translate(-bounds.center());
    painter.setPen(Qt::black);
    painter.setBrush(Qt::white);
    painter.drawPath(path);
}
