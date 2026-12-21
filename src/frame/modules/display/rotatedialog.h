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

#pragma once

#include "screenoverlay.h"
#include "wayland/gxdescreen.h"
#include <QFuture>
#include <QPointer>
#include <QTimer>

namespace dcc::display {

class DisplayModel;
class RotateDialog : public ScreenOverlay
{
    Q_OBJECT
public:
    explicit RotateDialog(Monitor *monitor, QWidget *parent = nullptr);
    explicit RotateDialog(DisplayModel *model, QWidget *parent = nullptr);
    void captureGxdeSnapshot(const QFuture<QList<GxdeScreen::Output>> &snapshot);

Q_SIGNALS:
    void requestRotateAll(quint16 rotation) const;
    void requestRotate(Monitor *monitor, quint16 rotation) const;

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void paintOverlay(QPainter &painter, QWidget *surface) override;
    void showEvent(QShowEvent *event) override;

private:
    void init(Monitor *primary, const QList<Monitor *> &targets);
    void rotate();
    void repaintSurfaces();

    struct Original {
        QPointer<Monitor> monitor;
        quint16 rotation;
    };
    QList<Original> m_originals;
    QList<quint16> m_rotations;
    QTimer m_timer;
    QString m_tips;
    quint16 m_current = 1;
    QPointer<Monitor> m_primary;
    bool m_loading = false;
    bool m_savePending = false;
    int m_pendingSteps = 0;
    bool m_all = false;
    bool m_leftHanded = false;
    int m_remaining = 15;
};

} // namespace dcc::display
