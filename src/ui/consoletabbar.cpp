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

#include <QDebug>
#include <QMouseEvent>
#include <QShowEvent>
#include <QPushButton>
#include <QRect>
#include <QApplication>
#include <QAbstractButton>
#include <QProxyStyle>
#include <QPainter>
#include <QStyle>
#include <QStyleOption>

#include "ui/mainwindow.h"
#include "ui/consoletab.h"
#include "ui/consoletabbar.h"

namespace
{
constexpr int CloseButtonTopSpacing = 10;
constexpr int CloseButtonSize = 18;

class SpacedTabCloseStyle : public QProxyStyle
{
public:
    void drawPrimitive(PrimitiveElement element, const QStyleOption* option,
                       QPainter* painter, const QWidget* widget) const override
    {
        if (element == PE_IndicatorTabClose)
        {
            QStyleOption inset(*option);
            inset.rect.adjust(0, CloseButtonTopSpacing, 0, 0);

            QRectF buttonRect(QPointF(), QSizeF(CloseButtonSize, CloseButtonSize));
            buttonRect.moveCenter(QRectF(inset.rect).center());
            buttonRect.adjust(0.5, 0.5, -0.5, -0.5);

            const bool hovered = option->state & State_MouseOver;
            painter->save();
            painter->setRenderHint(QPainter::Antialiasing, true);
            painter->setPen(Qt::NoPen);
            painter->setBrush(hovered ? QColor(0xd9, 0x22, 0x22) : QColor(0, 0, 0, 22));
            painter->drawRoundedRect(buttonRect, 4.0, 4.0);

            const qreal crossInset = CloseButtonSize * 0.32;
            const QRectF cross = buttonRect.adjusted(crossInset, crossInset, -crossInset, -crossInset);
            QPen crossPen(hovered ? QColor(Qt::white) : QColor(0x6e, 0x6e, 0x6e), 1.8);
            crossPen.setCapStyle(Qt::RoundCap);
            painter->setPen(crossPen);
            painter->drawLine(cross.topLeft(), cross.bottomRight());
            painter->drawLine(cross.topRight(), cross.bottomLeft());
            painter->restore();
            return;
        }
        QProxyStyle::drawPrimitive(element, option, painter, widget);
    }
};
}

ConsoleTabBar::ConsoleTabBar(QWidget* parent)
    : QTabBar(parent)
    , addTabButton_(new QPushButton(this))
    , newMainWindow_(nullptr)
    , dragPending_(false)
    , dragging_(false)
{
    qDebug() << "ConsoleTabBar::ConsoleTabBar()";

    QTabBar::setFocusPolicy(Qt::NoFocus);
    QTabBar::setMovable(false);
    QTabBar::setContextMenuPolicy(Qt::ContextMenuPolicy::CustomContextMenu);

    addTabButton_->setObjectName(QStringLiteral("addTabBtn"));
    addTabButton_->setGeometry(QRect(0, 200, 26, 26));
    addTabButton_->setFocusPolicy(Qt::NoFocus);
    addTabButton_->setIcon(QIcon(":/icons/application_add_16x16.png"));

    connect(addTabButton_, &QPushButton::clicked, this, &ConsoleTabBar::addButtonClicked);
}

ConsoleTabBar::~ConsoleTabBar()
{
    qDebug() << "ConsoleTabBar::~ConsoleTabBar()";
    delete addTabButton_;
}

void ConsoleTabBar::tabInserted(int index)
{
    const auto side = static_cast<QTabBar::ButtonPosition>(
        style()->styleHint(QStyle::SH_TabBar_CloseButtonPosition, nullptr, this));
    auto* closeButton = qobject_cast<QAbstractButton*>(tabButton(index, side));
    if (closeButton)
    {
        const QSize nativeSize = closeButton->sizeHint();
        auto* closeStyle = new SpacedTabCloseStyle;
        closeStyle->setParent(closeButton);
        closeButton->setStyle(closeStyle);
        closeButton->setMinimumSize(qMax(nativeSize.width(), CloseButtonSize),
                                    qMax(nativeSize.height(), CloseButtonSize) + CloseButtonTopSpacing);
    }

    moveButton();
}

void ConsoleTabBar::tabRemoved(int)
{
    moveButton();
}

void ConsoleTabBar::moveButton()
{
    const int iLastTabIndex = count() - 1;

    if (iLastTabIndex != -1)
    {
        const QRect rect = tabRect(iLastTabIndex);
        addTabButton_->move(rect.left() + (rect.width() - addTabButton_->width()) / 2,
                            rect.bottom() + 4);
    }
}

void ConsoleTabBar::showEvent(QShowEvent* event)
{
    moveButton();
    QTabBar::showEvent(event);
}

void ConsoleTabBar::resizeEvent(QResizeEvent* event)
{
    QTabBar::resizeEvent(event);
    moveButton();
}

void ConsoleTabBar::mouseReleaseEvent(QMouseEvent* event)
{
    QTabBar::mouseReleaseEvent(event);
    if (event->button() == Qt::LeftButton)
    {
        newMainWindow_ = nullptr;
        dragPending_ = false;
        dragging_ = false;
    }
}

void ConsoleTabBar::mouseMoveEvent(QMouseEvent* event)
{
    if (!dragPending_ || !(event->buttons() & Qt::LeftButton))
    {
        dragPending_ = false;
        dragging_ = false;
        QTabBar::mouseMoveEvent(event);
        return;
    }

    const QPoint mouseGlobalPos = event->globalPosition().toPoint();
    if (!dragging_ && (mouseGlobalPos - dragStart_).manhattanLength() < QApplication::startDragDistance())
    {
        QTabBar::mouseMoveEvent(event);
        return;
    }
    dragging_ = true;

    QPoint pos = event->pos();
    QPoint globalPos = mouseGlobalPos - (newMainWindow_ ? detachedOffset_ : offset_);

    MainWindow* currentWindow = newMainWindow_ ? newMainWindow_ : qobject_cast<MainWindow*>(window());

    if (!currentWindow)
    {
        return;
    }

    // dragging single tab moves window
    if (currentWindow->getTabCount() == 1)
    {
        currentWindow->move(globalPos);

        // check if tab is over tabbar of other mainwindow
        const auto topLevelWidgets = QApplication::topLevelWidgets();
        for (QWidget* widget : topLevelWidgets)
        {
            MainWindow* otherWindow = qobject_cast<MainWindow*>(widget);
            if (otherWindow && otherWindow != currentWindow && otherWindow->isVisible())
            {
                QRect tabBarRect = otherWindow->getTabBarRect();

                // check if mouse is in tabbar rect
                if (tabBarRect.contains(mouseGlobalPos))
                {
                    // move tab to other mainwindow
                    otherWindow->attachTab(currentWindow->detachTab());
                    otherWindow->activateWindow();

                    // destroy current main window
                    currentWindow->hide();
                    currentWindow->deleteLater();
                    newMainWindow_ = nullptr;
                    dragPending_ = false;
                    dragging_ = false;

                    // FIXME: maybe emit(tabAttached) and move code to CTabWidget

                    break; // for
                }
            }
        }
    }
    else
    {
        if (!newMainWindow_)
        {
            const int iThreshold = 25;

            if (pos.x() < -iThreshold || pos.x() > QTabBar::rect().width() + iThreshold)
            {
                newMainWindow_ = new MainWindow;
                newMainWindow_->hide();
                newMainWindow_->setGeometry(currentWindow->geometry());
                newMainWindow_->show();
                newMainWindow_->move(mouseGlobalPos - detachedOffset_);

                emit tabDetached(currentIndex());
            }
            else
            {
                QTabBar::mouseMoveEvent(event);
            }
        }
    }
}

void ConsoleTabBar::mousePressEvent(QMouseEvent* event)
{
    QTabBar::mousePressEvent(event);

    if (event->button() == Qt::LeftButton)
    {
        MainWindow* mainWindow = qobject_cast<MainWindow*>(window());
        const int tabIndex = tabAt(event->pos());
        dragPending_ = mainWindow && tabIndex >= 0;
        dragging_ = false;
        if (dragPending_)
        {
            dragStart_ = event->globalPosition().toPoint();
            offset_ = dragStart_ - mainWindow->frameGeometry().topLeft();
            detachedOffset_ = offset_ - (tabRect(tabIndex).topLeft() - tabRect(0).topLeft());
        }
    }
}

MainWindow* ConsoleTabBar::getNewMainWindow() const
{
    return newMainWindow_;
}
QPoint ConsoleTabBar::getClickOffset() const
{
    return offset_;
}

// EOF <stefan@scheler.com>
