/*
 * Copyright (C) 2026 GXDE Technology Co., Ltd.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef AVATARCROPDIALOG_H
#define AVATARCROPDIALOG_H

#include <QDialog>
#include <QImage>
#include <QWidget>

namespace dcc {
namespace accounts {

// Square crop preview. The result is rendered as a circle by AvatarWidget /
// the QML Avatar, so the preview masks everything outside the circle too.
class AvatarCropCanvas : public QWidget
{
    Q_OBJECT

public:
    explicit AvatarCropCanvas(QWidget *parent = nullptr);

    bool loadImage(const QString &path);
    bool isValid() const { return !m_image.isNull(); }
    QImage croppedImage(int size = 512) const;

    int zoomPercent() const;
    void setZoomPercent(int percent);

Q_SIGNALS:
    void zoomPercentChanged(int percent);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private:
    qreal cropSide() const;
    qreal viewScale() const;
    void clampCenter();
    void setZoom(qreal zoom, const QPointF &anchor);

    QImage m_image;
    QPointF m_center;
    qreal m_zoom = 1.0;
    QPointF m_dragStart;
    QPointF m_dragCenter;
    bool m_dragging = false;
};

class AvatarCropDialog : public QDialog
{
    Q_OBJECT

public:
    explicit AvatarCropDialog(const QString &imagePath, QWidget *parent = nullptr);

    bool isValid() const;
    QImage croppedImage(int size = 512) const;

private:
    AvatarCropCanvas *m_canvas;
};

} // namespace accounts
} // namespace dcc

#endif // AVATARCROPDIALOG_H
