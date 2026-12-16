#include "gmock/gmock.h"

#include <QApplication>
#include <QAbstractButton>
#include <QFile>
#include <QImage>
#include <QMouseEvent>
#include <QPainter>
#include <QSignalSpy>
#include <QStyle>
#include <QStyleOption>
#include <QTabWidget>

#include "ui/consoletabbar.h"
#include "ui/mainwindow.h"

namespace
{
void sendMouseEvent(QWidget* widget, QEvent::Type type, const QPoint& local,
                    const QPoint& global, Qt::MouseButton button, Qt::MouseButtons buttons)
{
    QMouseEvent event(type, QPointF(local), QPointF(global), button, buttons, Qt::NoModifier);
    QApplication::sendEvent(widget, &event);
}
}

TEST(ConsoleTabBarTests, closeButtonsHaveSpaceAboveAndRemainClickable)
{
    QFile style(":/styles/superterm.qss");
    ASSERT_TRUE(style.open(QIODevice::ReadOnly));
    MainWindow window;
    window.setStyleSheet(style.readAll());
    auto* tabs = window.findChild<QTabWidget*>("tabWidget");
    ASSERT_TRUE(tabs);
    tabs->addTab(new QWidget, "First");
    tabs->addTab(new QWidget, "Second");
    window.show();
    QApplication::processEvents();

    auto* bar = tabs->findChild<ConsoleTabBar*>();
    ASSERT_TRUE(bar);
    QObject::disconnect(bar, &QTabBar::tabCloseRequested, nullptr, nullptr);
    const auto side = static_cast<QTabBar::ButtonPosition>(
        bar->style()->styleHint(QStyle::SH_TabBar_CloseButtonPosition, nullptr, bar));
    for (int i = 0; i < tabs->count(); ++i)
    {
        auto* button = qobject_cast<QAbstractButton*>(bar->tabButton(i, side));
        ASSERT_TRUE(button);
        EXPECT_GE(button->height(), button->sizeHint().height() + 6);

        QImage icon(button->size(), QImage::Format_ARGB32_Premultiplied);
        icon.fill(Qt::transparent);
        QStyleOption option;
        option.initFrom(button);
        option.state |= QStyle::State_Enabled | QStyle::State_Raised | QStyle::State_Selected;
        QPainter painter(&icon);
        button->style()->drawPrimitive(QStyle::PE_IndicatorTabClose, &option, &painter, button);
        painter.end();
        int firstIconRow = icon.height();
        for (int y = 0; y < icon.height(); ++y)
        {
            for (int x = 0; x < icon.width(); ++x)
            {
                if (qAlpha(icon.pixel(x, y)) != 0)
                {
                    firstIconRow = qMin(firstIconRow, y);
                }
            }
        }
        EXPECT_GE(firstIconRow, 6);
        EXPECT_LT(firstIconRow, icon.height());

        QSignalSpy closeRequested(bar, &QTabBar::tabCloseRequested);
        button->click();
        ASSERT_EQ(1, closeRequested.count());
        EXPECT_EQ(i, closeRequested.takeFirst().at(0).toInt());
    }
}

TEST(ConsoleTabBarTests, onlyMovesWindowForAnIntentionalLeftTabDrag)
{
    MainWindow window;
    auto* tabs = window.findChild<QTabWidget*>("tabWidget");
    ASSERT_TRUE(tabs);
    tabs->addTab(new QWidget, "Test");
    window.move(100, 100);
    window.show();
    QApplication::processEvents();

    auto* bar = tabs->findChild<ConsoleTabBar*>();
    ASSERT_TRUE(bar);
    const QPoint local = bar->tabRect(0).center();
    const QPoint start = bar->mapToGlobal(local);
    const QPoint initialPosition = window.pos();

    sendMouseEvent(bar, QEvent::MouseMove, local, start, Qt::NoButton, Qt::NoButton);
    EXPECT_EQ(initialPosition, window.pos());

    sendMouseEvent(bar, QEvent::MouseButtonPress, local, start, Qt::RightButton, Qt::RightButton);
    sendMouseEvent(bar, QEvent::MouseMove, local + QPoint(40, 0), start + QPoint(40, 0), Qt::NoButton, Qt::RightButton);
    sendMouseEvent(bar, QEvent::MouseButtonRelease, local + QPoint(40, 0), start + QPoint(40, 0), Qt::RightButton, Qt::NoButton);
    EXPECT_EQ(initialPosition, window.pos());

    sendMouseEvent(bar, QEvent::MouseButtonPress, local, start, Qt::LeftButton, Qt::LeftButton);
    sendMouseEvent(bar, QEvent::MouseMove, local + QPoint(1, 0), start + QPoint(1, 0), Qt::NoButton, Qt::LeftButton);
    EXPECT_EQ(initialPosition, window.pos());
    const QPoint delta(QApplication::startDragDistance() + 10, 0);
    sendMouseEvent(bar, QEvent::MouseMove, local + delta, start + delta, Qt::NoButton, Qt::LeftButton);
    EXPECT_EQ(initialPosition + delta, window.pos());
    sendMouseEvent(bar, QEvent::MouseButtonRelease, local + delta, start + delta, Qt::LeftButton, Qt::NoButton);

    const QPoint afterDrag = window.pos();
    sendMouseEvent(bar, QEvent::MouseMove, local, start + delta, Qt::NoButton, Qt::NoButton);
    EXPECT_EQ(afterDrag, window.pos());
}

TEST(ConsoleTabBarTests, continuesMovingTheDetachedWindow)
{
    MainWindow window;
    auto* tabs = window.findChild<QTabWidget*>("tabWidget");
    ASSERT_TRUE(tabs);
    tabs->addTab(new QWidget, "First");
    tabs->addTab(new QWidget, "Second");
    window.move(200, 200);
    window.show();
    QApplication::processEvents();

    auto* bar = tabs->findChild<ConsoleTabBar*>();
    ASSERT_TRUE(bar);
    QObject::disconnect(bar, &ConsoleTabBar::tabDetached, tabs, nullptr);
    QObject::connect(bar, &ConsoleTabBar::tabDetached, tabs, [bar, tabs](int index) {
        tabs->removeTab(index);
        bar->getNewMainWindow()->findChild<QTabWidget*>("tabWidget")->addTab(new QWidget, "Detached");
    });

    const QPoint local = bar->tabRect(1).center();
    const QPoint start = bar->mapToGlobal(local);
    const QPoint sourcePosition = window.pos();
    const QPoint detachedLocal(-40, local.y());
    const QPoint detachedGlobal = start + detachedLocal - local;
    sendMouseEvent(bar, QEvent::MouseButtonPress, local, start, Qt::LeftButton, Qt::LeftButton);
    sendMouseEvent(bar, QEvent::MouseMove, detachedLocal, detachedGlobal, Qt::NoButton, Qt::LeftButton);
    MainWindow* detached = bar->getNewMainWindow();
    ASSERT_TRUE(detached);
    EXPECT_EQ(sourcePosition, window.pos());

    const QPoint detachedPosition = detached->pos();
    const QPoint delta(-20, 10);
    sendMouseEvent(bar, QEvent::MouseMove, detachedLocal + delta, detachedGlobal + delta, Qt::NoButton, Qt::LeftButton);
    EXPECT_EQ(sourcePosition, window.pos());
    EXPECT_EQ(detachedPosition + delta, detached->pos());
    sendMouseEvent(bar, QEvent::MouseButtonRelease, detachedLocal + delta, detachedGlobal + delta, Qt::LeftButton, Qt::NoButton);
    delete detached;
}
