/*
 * This file is part of superterm.
 *
 * Copyright (c) 2014-2018 Stefan Scheler.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include <QEvent>
#include <QImage>
#include <QPainter>
#include <QStyleOptionButton>
#include <QtMath>

#include "ui/widgets/colorswatchbutton.h"

ColorSwatchButton::ColorSwatchButton(QWidget* parent)
    : QPushButton(parent)
    , color_(Qt::red)
    , cachedDpr_(0)
{
    setCursor(Qt::PointingHandCursor);
    setAttribute(Qt::WA_Hover);
}

QColor ColorSwatchButton::color() const
{
    return color_;
}

void ColorSwatchButton::setColor(const QColor& color)
{
    color_ = color;
    update();
}

void ColorSwatchButton::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::StyleChange)
    {
        cachedSize_ = QSize();
    }

    QPushButton::changeEvent(event);
}

QRect ColorSwatchButton::frameRect()
{
    const qreal dpr = devicePixelRatioF();

    if (cachedSize_ == size() && qFuzzyCompare(cachedDpr_, dpr))
    {
        return cachedFrameRect_;
    }

    // Let the style draw a regular button bevel off-screen and measure where it ends up;
    // styles such as Windows 11 inset the visible frame from the widget rectangle.
    QStyleOptionButton option;
    initStyleOption(&option);
    option.state &= ~(QStyle::State_HasFocus | QStyle::State_MouseOver | QStyle::State_Sunken);
    option.rect = QRect(QPoint(0, 0), size());

    QImage image(size() * dpr, QImage::Format_ARGB32_Premultiplied);
    image.setDevicePixelRatio(dpr);
    image.fill(Qt::transparent);
    {
        QPainter painter(&image);
        style()->drawControl(QStyle::CE_PushButtonBevel, &option, &painter, this);
    }

    int left = image.width(), top = image.height(), right = -1, bottom = -1;
    for (int y = 0; y < image.height(); ++y)
    {
        const QRgb* line = reinterpret_cast<const QRgb*>(image.constScanLine(y));
        for (int x = 0; x < image.width(); ++x)
        {
            if (qAlpha(line[x]) > 40)
            {
                left = qMin(left, x);
                right = qMax(right, x);
                top = qMin(top, y);
                bottom = qMax(bottom, y);
            }
        }
    }

    if (right < 0)
    {
        cachedFrameRect_ = rect();
    }
    else
    {
        cachedFrameRect_ = QRect(QPoint(qFloor(left / dpr), qFloor(top / dpr)),
                                 QPoint(qCeil((right + 1) / dpr) - 1, qCeil((bottom + 1) / dpr) - 1));
    }

    cachedSize_ = size();
    cachedDpr_ = dpr;

    return cachedFrameRect_;
}

void ColorSwatchButton::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);

    QColor fill = color_;
    if (isDown())
    {
        fill = fill.darker(115);
    }
    else if (underMouse())
    {
        fill = fill.lighter(112);
    }

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(QPen(color_.darker(150), 1.0));
    painter.setBrush(fill);
    painter.drawRoundedRect(QRectF(frameRect()).adjusted(0.5, 0.5, -0.5, -0.5), 4.0, 4.0);

    if (hasFocus())
    {
        QStyleOptionFocusRect focusOption;
        focusOption.initFrom(this);
        focusOption.rect = frameRect().adjusted(2, 2, -2, -2);
        style()->drawPrimitive(QStyle::PE_FrameFocusRect, &focusOption, &painter, this);
    }
}

// EOF <stefan@scheler.com>
