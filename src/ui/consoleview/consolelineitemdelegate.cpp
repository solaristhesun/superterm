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

#include <QPainter>
#include <QTextLayout>
#include <QTextOption>

#include "consolelineitemdelegate.h"
#include "models/consoleline.h"
#include "ui/consoleview/consoleview.h"

ConsoleLineItemDelegate::ConsoleLineItemDelegate(ConsoleView *consoleView)
    : QItemDelegate(consoleView)
    , consoleView_(consoleView)
    , timestampFormat_("[yyyy-MM-dd HH:mm:ss.zzz]")
    , timestampWidth_(0)
    , cursorWidth_(0)
    , fontHeight_(0)
{
    // currently empty
}

QSize ConsoleLineItemDelegate::sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    const ConsoleLine line = index.data().value<ConsoleLine>();
    QTextLayout layout(line.text(), consoleView_->font());
    layoutText(layout);
    const int numLines = qMax(1, layout.lineCount());

    const QSize size(option.rect.width(), (fontHeight_+2) * numLines);

    return size;
}

void ConsoleLineItemDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    ConsoleLine line = index.data().value<ConsoleLine>();
    QString timestamp = line.timestamp().toString(timestampFormat_);
    QString text = line.text();
    QColor backgroundColor = line.color();

    int xTextStart = 0;

    QRect textRect = option.rect.adjusted(0,+1,0,-1);

    painter->setFont(consoleView_->font());

    // paint background of line
    if (option.state & QStyle::State_Selected)
    {
        painter->fillRect(option.rect, consoleView_->palette().highlight());
    }
    else if (backgroundColor.isValid())
    {
        painter->fillRect(option.rect, backgroundColor);
    }

    // paint timestamp
    if (consoleView_->timestampsEnabled())
    {
        painter->setPen(consoleView_->textColor().darker(105));
        painter->drawText(textRect, timestamp);
        painter->drawLine(timestampWidth()+2,option.rect.y(),timestampWidth()+2,option.rect.bottom());
        xTextStart += timestampWidth() + 6;
    }

    // draw text
    painter->setPen(consoleView_->textColor());

    QTextLayout layout(text, consoleView_->font());
    layoutText(layout);
    layout.draw(painter, QPointF(xTextStart, option.rect.y() + 1));

    // draw cursor
    if (index.row() == index.model()->rowCount()-1)
    {
        painter->setBrush(QBrush(Qt::white, Qt::SolidPattern));
        const int lastLine = qMax(0, layout.lineCount() - 1);
        const qreal cursorX = layout.lineCount() ? layout.lineAt(lastLine).cursorToX(text.size()) : 0;
        painter->drawRect(QRectF(xTextStart + cursorX, option.rect.y() + lastLine * (fontHeight_ + 2),
                                 cursorWidth_, fontHeight_));
    }
}

int ConsoleLineItemDelegate::timestampWidth() const
{
    return timestampWidth_;
}

void ConsoleLineItemDelegate::layoutText(QTextLayout& layout) const
{
    const int textStart = consoleView_->timestampsEnabled() ? timestampWidth() + 6 : 0;
    const int width = qMax(1, consoleView_->viewport()->width() - textStart - cursorWidth_ - 1);
    QTextOption option;
    option.setWrapMode(QTextOption::WrapAnywhere);
    layout.setTextOption(option);
    layout.beginLayout();
    int lineNumber = 0;
    while (true)
    {
        QTextLine line = layout.createLine();
        if (!line.isValid())
            break;
        line.setLineWidth(width);
        line.setPosition(QPointF(0, lineNumber++ * (fontHeight_ + 2)));
    }
    layout.endLayout();
}

void ConsoleLineItemDelegate::updateFontMetrics()
{
    QFontMetrics metrics(consoleView_->font());
    timestampWidth_ = metrics.horizontalAdvance(timestampFormat_);
    cursorWidth_ = metrics.averageCharWidth();
    fontHeight_ = metrics.height();
}

// EOF <stefan@scheler.com>
