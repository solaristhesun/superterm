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

#ifndef HIGHLIGHTINGITEMDELEGATE_H
#define HIGHLIGHTINGITEMDELEGATE_H

#include <QStyledItemDelegate>

// Paints each pattern on its highlight color (as it appears in the console)
// with a delete icon on the right side of each row.
class HighlightingItemDelegate : public QStyledItemDelegate
{
    Q_OBJECT

public:
    explicit HighlightingItemDelegate(QObject* parent = nullptr);

    void  paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override;
    QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override;
    bool  editorEvent(QEvent* event, QAbstractItemModel* model, const QStyleOptionViewItem& option, const QModelIndex& index) override;

signals:
    void deleteRequested(const QModelIndex& index);
    void colorChangeRequested(const QModelIndex& index);

private:
    QRect deleteIconRect(const QRect& rowRect) const;
    void  paintDeleteButton(QPainter* painter, const QRect& rect, bool rowHovered, bool iconHovered) const;
};

#endif // HIGHLIGHTINGITEMDELEGATE_H
