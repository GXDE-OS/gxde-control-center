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

#include "rotatedialog.h"
#include "displaymodel.h"
#include <QFutureWatcher>
#include <algorithm>
#include <utility>

#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QKeyEvent>
#include <QMouseEvent>

using namespace dcc::display;

RotateDialog::RotateDialog(Monitor *monitor, QWidget *parent)
    : ScreenOverlay(parent)
{
    init(monitor, {monitor});
}

RotateDialog::RotateDialog(DisplayModel *model, QWidget *parent)
    : ScreenOverlay(parent), m_all(true)
{
    init(model->primaryMonitor(), model->monitorList());
    connect(model, &DisplayModel::monitorListChanged, this, &QDialog::reject);
}

void RotateDialog::init(Monitor *primary, const QList<Monitor *> &targets)
{
    auto *screen = screenForMonitor(primary);
    if (!primary || !screen) {
        QTimer::singleShot(0, this, &QDialog::reject);
        return;
    }
    cover(screen, true);
    if (m_all) {
        for (auto *other : QGuiApplication::screens())
            if (other != screen)
                cover(other, true);
    }

    m_primary = primary;
    m_current = primary->rotate();
    m_rotations = primary->rotateList();
    for (auto *target : targets) {
        if (!target->enabled())
            continue;
        m_originals.append({target, target->rotate()});
        connect(target, &QObject::destroyed, this, &QDialog::reject);
        const auto supported = target->rotateList();
        m_rotations.removeIf([&supported](quint16 value) { return !supported.contains(value); });
    }
    // This transaction must not consume the enclosing settings snapshot.
    connect(this, &QDialog::rejected, this, [this] {
        if (!m_timer.isActive())
            return;
        m_timer.stop();
        for (const auto &original : std::as_const(m_originals))
            if (original.monitor)
                Q_EMIT requestRotate(original.monitor, original.rotation);
    });
    connect(this, &QDialog::accepted, &m_timer, &QTimer::stop);
    m_tips = QCoreApplication::translate("RotateDialog",
        "Left click to rotate, right click to restore and exit, press Ctrl+S to save.\nIf no operation, the display will be restored after %1s.");
    m_timer.setInterval(1000);
    m_timer.setTimerType(Qt::PreciseTimer);
    connect(&m_timer, &QTimer::timeout, this, [this] {
        if (--m_remaining == 0)
            reject();
        else
            repaintSurfaces();
    });

    auto message = QDBusMessage::createMethodCall(QStringLiteral("com.deepin.daemon.InputDevices"),
        QStringLiteral("/com/deepin/daemon/InputDevice/Mouse"), QStringLiteral("org.freedesktop.DBus.Properties"),
        QStringLiteral("Get"));
    message << QStringLiteral("com.deepin.daemon.InputDevice.Mouse") << QStringLiteral("LeftHanded");
    message.setAutoStartService(false);
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(message, 1000), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher] {
        QDBusPendingReply<QDBusVariant> reply = *watcher;
        if (reply.isValid())
            m_leftHanded = reply.value().variant().toBool();
        watcher->deleteLater();
    });
}

void RotateDialog::captureGxdeSnapshot(const QFuture<QList<GxdeScreen::Output>> &snapshot)
{
    m_loading = true;
    connect(this, &QDialog::finished, this, [this] { m_loading = false; });
    auto *watcher = new QFutureWatcher<QList<GxdeScreen::Output>>(this);
    connect(watcher, &QFutureWatcherBase::finished, this, [this, watcher] {
        watcher->deleteLater();
        if (!m_loading)
            return;
        const auto outputs = watcher->result();
        for (auto &original : m_originals) {
            const auto output = std::find_if(outputs.cbegin(), outputs.cend(), [&original](const auto &item) {
                return original.monitor && item.enabled && item.name == original.monitor->name();
            });
            // Never preview an output whose orientation cannot be restored.
            if (output == outputs.cend() || output->transform < 0 || output->transform > 3) {
                reject();
                return;
            }
            original.rotation = GxdeScreen::transformToRotation(output->transform);
            if (original.monitor == m_primary)
                m_current = original.rotation;
        }
        m_loading = false;
        if (m_pendingSteps)
            rotate();
        if (m_savePending)
            accept();
    });
    watcher->setFuture(snapshot);
}

void RotateDialog::showEvent(QShowEvent *event)
{
    ScreenOverlay::showEvent(event);
    if (QGuiApplication::platformName() == QStringLiteral("xcb"))
        grabKeyboard();
}

void RotateDialog::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape)
        reject();
    else if (event->matches(QKeySequence::Save)) {
        if (m_loading && m_pendingSteps)
            m_savePending = true;
        else
            accept();
    }
}

void RotateDialog::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::RightButton)
        reject();
    else if (event->button() == Qt::LeftButton)
        rotate();
}

void RotateDialog::rotate()
{
    if (m_originals.isEmpty() || m_rotations.isEmpty())
        return;
    if (m_loading) {
        if (!m_savePending)
            ++m_pendingSteps;
        return;
    }
    const int count = m_rotations.size();
    const int index = m_rotations.indexOf(m_current);
    const int steps = m_pendingSteps ? std::exchange(m_pendingSteps, 0) % count : 1;
    m_current = m_rotations.at((index + count + (m_leftHanded ? -steps : steps)) % count);
    m_remaining = 15;
    m_timer.start();
    if (m_all)
        Q_EMIT requestRotateAll(m_current);
    else
        Q_EMIT requestRotate(m_originals.first().monitor, m_current);
    repaintSurfaces();
}

void RotateDialog::repaintSurfaces()
{
    for (auto *surface : std::as_const(m_surfaces))
        surface->update();
}

void RotateDialog::paintOverlay(QPainter &painter, QWidget *surface)
{
    painter.fillRect(surface->rect(), QColor(0, 0, 0, 153));
    painter.setPen(Qt::white);
    QString tips = m_tips.arg(m_remaining);
    if (!m_timer.isActive())
        tips = tips.section('\n', 0, 0);
    const int w = surface->width();
    const int h = surface->height();
    painter.translate(w / 2, h / 2);
    for (int edge = 0; edge < 4; ++edge) {
        const int length = edge % 2 ? h : w;
        const int depth = edge % 2 ? w : h;
        painter.drawText(QRect(-length / 2 + 40, depth / 2 - 100, length - 80, 90),
                         Qt::AlignCenter | Qt::TextWordWrap, tips);
        painter.rotate(90);
    }
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(255, 255, 255, 210));
    painter.drawRoundedRect(QRect(-70, -70, 140, 140), 10, 10);
    static const QIcon icon(QStringLiteral(":/display/themes/common/icon/rotate.svg"));
    icon.paint(&painter, QRect(-32, -32, 64, 64));
}
