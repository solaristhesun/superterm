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

#include <QCursor>
#include <QMouseEvent>
#include <QPainter>

#include "ui/highlightingitemdelegate.h"

namespace
{
const int kIconSize = 18;
const int kMargin = 6;
}

HighlightingItemDelegate::HighlightingItemDelegate(QObject* parent)
    : QStyledItemDelegate(parent)
{
    // currently empty
}

QRect HighlightingItemDelegate::deleteIconRect(const QRect& rowRect) const
{
    return QRect(rowRect.right() - kMargin - kIconSize + 1,
                 rowRect.center().y() - kIconSize / 2 + 1,
                 kIconSize, kIconSize);
}

void HighlightingItemDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    const QColor  color = index.data(Qt::BackgroundRole).value<QColor>();
    const QString pattern = index.data(Qt::DisplayRole).toString();
    const bool    rowHovered = option.state & QStyle::State_MouseOver;

    painter->save();

    const QRect rowRect = option.rect.adjusted(1, 1, -1, -1);
    painter->fillRect(rowRect, color.isValid() ? color : option.palette.base().color());

    const QRect iconRect = deleteIconRect(rowRect);
    const bool  iconHovered = rowHovered && option.widget &&
                              iconRect.adjusted(-3, -3, 3, 3).contains(option.widget->mapFromGlobal(QCursor::pos()));
    paintDeleteButton(painter, iconRect, rowHovered, iconHovered);

    const QColor textColor = (color.isValid() && color.lightnessF() < 0.5) ? QColor(Qt::white) : QColor(Qt::black);
    painter->setFont(option.font);
    painter->setPen(textColor);
    const QRect   textRect(rowRect.left() + kMargin, rowRect.top(),
                           iconRect.left() - kMargin - rowRect.left() - kMargin, rowRect.height());
    const QString elided = QFontMetrics(option.font).elidedText(pattern, Qt::ElideRight, textRect.width());
    painter->drawText(textRect, Qt::AlignVCenter | Qt::AlignLeft, elided);

    painter->restore();
}

void HighlightingItemDelegate::paintDeleteButton(QPainter* painter, const QRect& rect, bool rowHovered, bool iconHovered) const
{
    painter->setRenderHint(QPainter::Antialiasing, true);

    const QRectF circle = QRectF(rect).adjusted(0.5, 0.5, -0.5, -0.5);

    if (iconHovered)
    {
        painter->setPen(Qt::NoPen);
        painter->setBrush(QColor(0xd9, 0x22, 0x22));
    }
    else
    {
        painter->setPen(QPen(QColor(0, 0, 0, rowHovered ? 110 : 70), 1.0));
        painter->setBrush(QColor(255, 255, 255, rowHovered ? 255 : 210));
    }
    painter->drawEllipse(circle);

    const qreal inset = rect.width() * 0.32;
    const QRectF cross = circle.adjusted(inset, inset, -inset, -inset);
    QPen crossPen(iconHovered ? QColor(Qt::white) : QColor(0x50, 0x50, 0x50), 1.8);
    crossPen.setCapStyle(Qt::RoundCap);
    painter->setPen(crossPen);
    painter->drawLine(cross.topLeft(), cross.bottomRight());
    painter->drawLine(cross.topRight(), cross.bottomLeft());

    painter->setRenderHint(QPainter::Antialiasing, false);
}

QSize HighlightingItemDelegate::sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    QSize size = QStyledItemDelegate::sizeHint(option, index);
    size.setHeight(qMax(size.height(), qMax(QFontMetrics(option.font).height(), kIconSize) + 8));
    return size;
}

bool HighlightingItemDelegate::editorEvent(QEvent* event, QAbstractItemModel* model, const QStyleOptionViewItem& option, const QModelIndex& index)
{
    const QEvent::Type type = event->type();

    if (type == QEvent::MouseButtonPress || type == QEvent::MouseButtonRelease || type == QEvent::MouseButtonDblClick)
    {
        auto*       mouseEvent = static_cast<QMouseEvent*>(event);
        const QRect hitRect = deleteIconRect(option.rect.adjusted(1, 1, -1, -1)).adjusted(-3, -3, 3, 3);

        if (mouseEvent->button() != Qt::LeftButton)
        {
            return false;
        }

        if (hitRect.contains(mouseEvent->position().toPoint()))
        {
            if (type == QEvent::MouseButtonRelease)
            {
                emit deleteRequested(index);
            }
            return true;
        }

        if (type == QEvent::MouseButtonDblClick)
        {
            emit colorChangeRequested(index);
            return true;
        }
    }

    return QStyledItemDelegate::editorEvent(event, model, option, index);
}

// EOF <stefan@scheler.com>
