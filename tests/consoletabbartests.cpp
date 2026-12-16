#include "gmock/gmock.h"

#include <QApplication>
#include <QMouseEvent>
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
