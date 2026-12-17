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

#ifndef CLOSEBUTTONPAINTER_H
#define CLOSEBUTTONPAINTER_H

#include <QPainter>

// Shared look of the small close/delete buttons (tabs and highlighting list).
inline void paintCloseButton(QPainter* painter, const QRectF& rect, bool hovered,
                             const QColor& background = QColor(0, 0, 0, 22))
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    const QRectF buttonRect = rect.adjusted(0.5, 0.5, -0.5, -0.5);
    painter->setPen(Qt::NoPen);
    painter->setBrush(hovered ? QColor(0xd9, 0x22, 0x22) : background);
    painter->drawRoundedRect(buttonRect, 4.0, 4.0);

    const qreal  crossInset = qMin(rect.width(), rect.height()) * 0.32;
    const QRectF cross = buttonRect.adjusted(crossInset, crossInset, -crossInset, -crossInset);
    QPen         crossPen(hovered ? QColor(Qt::white) : QColor(0x6e, 0x6e, 0x6e), 1.8);
    crossPen.setCapStyle(Qt::RoundCap);
    painter->setPen(crossPen);
    painter->drawLine(cross.topLeft(), cross.bottomRight());
    painter->drawLine(cross.topRight(), cross.bottomLeft());

    painter->restore();
}

#endif // CLOSEBUTTONPAINTER_H
