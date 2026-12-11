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

#include "widgets/nextpagewidget.h"

#include <QHBoxLayout>
#include <QMouseEvent>
#include <QPainter>
#include <QStyle>
#include <QTextLayout>
#include <QtMath>

DWIDGET_USE_NAMESPACE

namespace dcc {
namespace widgets {

namespace {
// QLabel's WordWrap cannot split an SSID without spaces or hyphens. Use
// the same cached layout for measurement and painting, including such names.
class WrappedTitleLabel final : public NormalLabel
{
public:
    WrappedTitleLabel()
    {
        setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
        setWordWrap(true);
        setTextFormat(Qt::PlainText);
        m_layout.setCacheEnabled(true);
    }

    int heightForWidth(int width) const override
    {
        const auto margins = contentsMargins();
        layoutText(width - margins.left() - margins.right() - 2 * margin());
        return qCeil(m_layout.boundingRect().height()) + margins.top() + margins.bottom() + 2 * margin();
    }

protected:
    void paintEvent(QPaintEvent *event) override
    {
        QFrame::paintEvent(event);
        const QRect rect = contentsRect().adjusted(margin(), margin(), -margin(), -margin());
        layoutText(rect.width());
        const qreal height = m_layout.boundingRect().height();
        qreal y = rect.top();
        if (alignment() & Qt::AlignVCenter)
            y += (rect.height() - height) / 2;
        else if (alignment() & Qt::AlignBottom)
            y += rect.height() - height;

        QPainter painter(this);
        painter.setPen(palette().color(foregroundRole()));
        painter.setClipRect(rect);
        m_layout.draw(&painter, QPointF(rect.left(), y));
    }

private:
    void layoutText(int width) const
    {
        width = qMax(1, width);
        const auto horizontalAlignment = QStyle::visualAlignment(layoutDirection(), alignment()) & Qt::AlignHorizontal_Mask;
        if (m_width == width && m_text == text() && m_layout.font() == font()
            && m_layout.textOption().alignment() == horizontalAlignment
            && m_layout.textOption().textDirection() == layoutDirection())
            return;

        m_width = width;
        if (m_text != text()) {
            m_text = text();
            // QTextLayout lays out one paragraph; line separators retain
            // explicit newlines without changing the label's public text.
            if (m_text.contains(QLatin1Char('\n'))) {
                QString displayText = m_text;
                displayText.replace(QLatin1Char('\n'), QChar::LineSeparator);
                m_layout.setText(displayText);
            } else {
                m_layout.setText(m_text);
            }
        }
        m_layout.setFont(font());
        QTextOption option;
        option.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
        option.setAlignment(horizontalAlignment);
        option.setTextDirection(layoutDirection());
        m_layout.setTextOption(option);
        m_layout.beginLayout();
        qreal y = 0;
        for (QTextLine line = m_layout.createLine(); line.isValid(); line = m_layout.createLine()) {
            line.setLineWidth(width);
            line.setPosition(QPointF(0, y));
            y += line.height();
        }
        m_layout.endLayout();
    }

    mutable QTextLayout m_layout;
    mutable QString m_text;
    mutable int m_width = -1;
};
}

NextPageWidget::NextPageWidget(QFrame *parent)
    : SettingsItem(parent),
      m_title(new WrappedTitleLabel),
      m_value(new TipsLabel),
      m_nextPageBtn(new dcc::widgets::NextButton)
{
    m_value->setWordWrap(true);
    m_value->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    QHBoxLayout *mainLayout = new QHBoxLayout;
    mainLayout->setSpacing(0);
    mainLayout->setContentsMargins(20, 8, 10, 8);
    mainLayout->addWidget(m_title, 1);
    mainLayout->addSpacing(10);
    mainLayout->addWidget(m_value);
    mainLayout->addSpacing(5);
    mainLayout->addWidget(m_nextPageBtn);

    setMinimumHeight(36);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    setLayout(mainLayout);
    setObjectName("NextPageWidget");

    connect(m_nextPageBtn, &widgets::NextButton::clicked, this, &NextPageWidget::acceptNextPage);
    connect(m_nextPageBtn, &widgets::NextButton::clicked, this, &NextPageWidget::clicked);
}

void NextPageWidget::setTitle(const QString &title)
{
    m_title->setText(title);

    setAccessibleName(title);
}

void NextPageWidget::setValue(const QString &value)
{
    m_value->setText(value);
}

void NextPageWidget::setIcon(const QPixmap &icon)
{
    m_value->setPixmap(icon);
}

void NextPageWidget::mouseReleaseEvent(QMouseEvent *e)
{
    SettingsItem::mousePressEvent(e);

    if (e->button() != Qt::LeftButton) {
        return;
    }

    Q_EMIT selected();
    Q_EMIT clicked();
}

}
}
