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

#ifndef COLORSWATCHBUTTON_H
#define COLORSWATCHBUTTON_H

#include <QColor>
#include <QPushButton>

// Push button that is painted as a solid color box exactly covering the area
// the current style uses for a regular button frame, so it lines up with them.
class ColorSwatchButton : public QPushButton
{
    Q_OBJECT

public:
    explicit ColorSwatchButton(QWidget* parent = nullptr);

    QColor color() const;
    void   setColor(const QColor& color);

protected:
    void paintEvent(QPaintEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    QRect frameRect();

    QColor color_;
    QRect  cachedFrameRect_;
    QSize  cachedSize_;
    qreal  cachedDpr_;
};

#endif // COLORSWATCHBUTTON_H
