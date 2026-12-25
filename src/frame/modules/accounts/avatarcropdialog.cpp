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

#include "avatarcropdialog.h"

#include <QDialogButtonBox>
#include <QFont>
#include <QHBoxLayout>
#include <QImageReader>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSlider>
#include <QVBoxLayout>
#include <QWheelEvent>

#include <cmath>

namespace dcc {
namespace accounts {

namespace {

constexpr int CanvasSize = 360;
constexpr int MaxSourceSize = 2048;
constexpr int MinZoomPercent = 100;
constexpr int MaxZoomPercent = 500;

} // namespace

AvatarCropCanvas::AvatarCropCanvas(QWidget *parent)
    : QWidget(parent)
{
    setFixedSize(CanvasSize, CanvasSize);
    setCursor(Qt::OpenHandCursor);
    setAttribute(Qt::WA_Hover);
}

bool AvatarCropCanvas::loadImage(const QString &path)
{
    QImageReader reader(path);
    reader.setAutoTransform(true);
    QImage image = reader.read();
    if (image.isNull()) {
        return false;
    }

    if (image.width() > MaxSourceSize || image.height() > MaxSourceSize) {
        image = image.scaled(MaxSourceSize, MaxSourceSize,
                             Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }

    m_image = image.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    m_zoom = 1.0;
    m_center = QRectF(m_image.rect()).center();
    clampCenter();
    update();
    return true;
}

qreal AvatarCropCanvas::cropSide() const
{
    return qMin(m_image.width(), m_image.height()) / m_zoom;
}

qreal AvatarCropCanvas::viewScale() const
{
    return width() / cropSide();
}

void AvatarCropCanvas::clampCenter()
{
    const qreal half = cropSide() / 2.0;
    m_center.setX(qBound(half, m_center.x(), m_image.width() - half));
    m_center.setY(qBound(half, m_center.y(), m_image.height() - half));
}

int AvatarCropCanvas::zoomPercent() const
{
    return qRound(m_zoom * 100.0);
}

void AvatarCropCanvas::setZoom(qreal zoom, const QPointF &anchor)
{
    zoom = qBound(1.0, zoom, MaxZoomPercent / 100.0);
    if (qFuzzyCompare(zoom, m_zoom)) {
        return;
    }

    const QPointF oldTopLeft = m_center - QPointF(cropSide() / 2.0, cropSide() / 2.0);
    const QPointF imagePoint = oldTopLeft + anchor / viewScale();

    m_zoom = zoom;
    const qreal newSide = cropSide();
    const QPointF newTopLeft = imagePoint - anchor / viewScale();
    m_center = newTopLeft + QPointF(newSide / 2.0, newSide / 2.0);
    clampCenter();

    update();
    Q_EMIT zoomPercentChanged(zoomPercent());
}

void AvatarCropCanvas::setZoomPercent(int percent)
{
    setZoom(qBound(MinZoomPercent, percent, MaxZoomPercent) / 100.0,
            QPointF(width() / 2.0, height() / 2.0));
}

QImage AvatarCropCanvas::croppedImage(int size) const
{
    if (m_image.isNull()) {
        return QImage();
    }

    const qreal side = cropSide();
    const QRectF region(m_center.x() - side / 2.0, m_center.y() - side / 2.0, side, side);
    const QRect source = region.toAlignedRect().intersected(m_image.rect());
    if (source.isEmpty()) {
        return QImage();
    }

    const QImage cropped = m_image.copy(source);
    if (size <= 0) {
        return cropped;
    }
    return cropped.scaled(size, size, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
}

void AvatarCropCanvas::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);

    if (!m_image.isNull()) {
        const qreal side = cropSide();
        const qreal scale = viewScale();
        const QPointF topLeft = m_center - QPointF(side / 2.0, side / 2.0);

        painter.save();
        painter.translate(-topLeft * scale);
        painter.scale(scale, scale);
        painter.drawImage(QPointF(0, 0), m_image);
        painter.restore();

        const QRectF circleRect = QRectF(rect()).adjusted(1.5, 1.5, -1.5, -1.5);
        QPainterPath outside;
        outside.addRect(rect());
        QPainterPath circle;
        circle.addEllipse(circleRect);
        painter.fillPath(outside.subtracted(circle), QColor(0, 0, 0, 130));

        painter.setPen(QPen(QColor(255, 255, 255, 230), 2));
        painter.setBrush(Qt::NoBrush);
        painter.drawEllipse(circleRect);
    } else {
        painter.fillRect(rect(), QColor(0, 0, 0, 40));
        painter.setPen(Qt::white);
        painter.drawText(rect(), Qt::AlignCenter, tr("The selected file is not a supported image."));
    }
}

void AvatarCropCanvas::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event);
        return;
    }

    m_dragging = true;
    m_dragStart = event->position();
    m_dragCenter = m_center;
    setCursor(Qt::ClosedHandCursor);
    event->accept();
}

void AvatarCropCanvas::mouseMoveEvent(QMouseEvent *event)
{
    if (!m_dragging) {
        QWidget::mouseMoveEvent(event);
        return;
    }

    const QPointF delta = event->position() - m_dragStart;
    m_center = m_dragCenter - delta / viewScale();
    clampCenter();
    update();
    event->accept();
}

void AvatarCropCanvas::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        m_dragging = false;
        setCursor(Qt::OpenHandCursor);
        event->accept();
        return;
    }
    QWidget::mouseReleaseEvent(event);
}

void AvatarCropCanvas::wheelEvent(QWheelEvent *event)
{
    const int delta = event->angleDelta().y();
    if (delta == 0) {
        event->ignore();
        return;
    }

    const qreal factor = delta > 0 ? 1.1 : 1.0 / 1.1;
    setZoom(m_zoom * factor, event->position());
    event->accept();
}

AvatarCropDialog::AvatarCropDialog(const QString &imagePath, QWidget *parent)
    : QDialog(parent)
    , m_canvas(new AvatarCropCanvas(this))
{
    setWindowTitle(tr("Crop Avatar"));
    setModal(true);

    m_canvas->loadImage(imagePath);

    QLabel *title = new QLabel(tr("Crop Avatar"), this);
    QFont titleFont = title->font();
    titleFont.setBold(true);
    title->setFont(titleFont);

    QLabel *hint = new QLabel(m_canvas->isValid()
                                  ? tr("Drag to move, scroll to zoom")
                                  : tr("The selected file is not a supported image."),
                              this);
    hint->setAlignment(Qt::AlignCenter);
    hint->setWordWrap(true);

    QLabel *zoomLabel = new QLabel(tr("Zoom"), this);
    QSlider *zoomSlider = new QSlider(Qt::Horizontal, this);
    zoomSlider->setRange(MinZoomPercent, MaxZoomPercent);
    zoomSlider->setSingleStep(10);
    zoomSlider->setPageStep(25);
    zoomSlider->setValue(m_canvas->zoomPercent());
    zoomSlider->setEnabled(m_canvas->isValid());

    QLabel *zoomValue = new QLabel(QStringLiteral("%1%").arg(m_canvas->zoomPercent()), this);
    zoomValue->setMinimumWidth(48);
    zoomValue->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    connect(zoomSlider, &QSlider::valueChanged, m_canvas, &AvatarCropCanvas::setZoomPercent);
    connect(m_canvas, &AvatarCropCanvas::zoomPercentChanged, this, [zoomSlider, zoomValue](int percent) {
        zoomValue->setText(QStringLiteral("%1%").arg(percent));
        if (zoomSlider->value() != percent) {
            QSignalBlocker blocker(zoomSlider);
            zoomSlider->setValue(percent);
        }
    });

    QHBoxLayout *zoomLayout = new QHBoxLayout;
    zoomLayout->addWidget(zoomLabel);
    zoomLayout->addWidget(zoomSlider, 1);
    zoomLayout->addWidget(zoomValue);

    QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    if (QPushButton *okButton = buttons->button(QDialogButtonBox::Ok)) {
        okButton->setEnabled(m_canvas->isValid());
    }
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 20);
    layout->setSpacing(12);
    layout->addWidget(title);
    layout->addWidget(m_canvas, 0, Qt::AlignHCenter);
    layout->addWidget(hint);
    layout->addLayout(zoomLayout);
    layout->addWidget(buttons);

    setMinimumWidth(420);
}

bool AvatarCropDialog::isValid() const
{
    return m_canvas->isValid();
}

QImage AvatarCropDialog::croppedImage(int size) const
{
    return m_canvas->croppedImage(size);
}

} // namespace accounts
} // namespace dcc
