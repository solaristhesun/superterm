#include "gmock/gmock.h"

#include <QApplication>
#include <QAction>
#include <QAbstractButton>
#include <QFile>
#include <QImage>
#include <QMouseEvent>
#include <QPainter>
#include <QSignalSpy>
#include <QStyle>
#include <QStyleOption>
#include <QTabWidget>
#include <QScreen>
#include <QPointer>
#include <QMenu>
#include <QPushButton>

#include "ui/consoletabbar.h"
#include "ui/consoletab.h"
#include "ui/mainwindow.h"
#include "serial/portenumerator.h"

namespace
{
void sendMouseEvent(QWidget* widget, QEvent::Type type, const QPoint& local,
                    const QPoint& global, Qt::MouseButton button, Qt::MouseButtons buttons)
{
    QMouseEvent event(type, QPointF(local), QPointF(global), button, buttons, Qt::NoModifier);
    QApplication::sendEvent(widget, &event);
}
}

TEST(ConsoleTabBarTests, addButtonRemainsCenteredBelowLastTab)
{
    QFile style(":/styles/superterm.qss");
    ASSERT_TRUE(style.open(QIODevice::ReadOnly));
    ConsoleTabBar bar;
    bar.setShape(QTabBar::RoundedWest);
    bar.setStyleSheet(style.readAll());
    bar.addTab("First");
    bar.show();
    QApplication::processEvents();

    auto* button = bar.findChild<QPushButton*>("addTabBtn");
    ASSERT_TRUE(button);
    const auto checkPosition = [&]() {
        const QRect lastTab = bar.tabRect(bar.count() - 1);
        EXPECT_LE(qAbs(button->geometry().center().x() - lastTab.center().x()), 1);
        EXPECT_EQ(lastTab.bottom() + 4, button->y());
    };
    checkPosition();

    bar.addTab("Second");
    QApplication::processEvents();
    checkPosition();
    bar.resize(bar.width() + 40, bar.height() + 40);
    QApplication::processEvents();
    checkPosition();
    bar.removeTab(1);
    QApplication::processEvents();
    checkPosition();

    QSignalSpy clicked(&bar, &ConsoleTabBar::addButtonClicked);
    button->click();
    EXPECT_EQ(1, clicked.count());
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
        EXPECT_GE(button->height(), button->sizeHint().height() + 10);

        QImage icon(button->size(), QImage::Format_ARGB32_Premultiplied);
        icon.fill(Qt::transparent);
        QStyleOption option;
        option.initFrom(button);
        option.state |= QStyle::State_Enabled | QStyle::State_Raised | QStyle::State_Selected;
        option.state &= ~QStyle::State_MouseOver;
        QPainter painter(&icon);
        button->style()->drawPrimitive(QStyle::PE_IndicatorTabClose, &option, &painter, button);
        painter.end();
        int firstIconRow = icon.height();
        int firstIconColumn = icon.width();
        int lastIconRow = -1;
        int lastIconColumn = -1;
        for (int y = 0; y < icon.height(); ++y)
        {
            for (int x = 0; x < icon.width(); ++x)
            {
                if (qAlpha(icon.pixel(x, y)) != 0)
                {
                    firstIconRow = qMin(firstIconRow, y);
                    firstIconColumn = qMin(firstIconColumn, x);
                    lastIconRow = qMax(lastIconRow, y);
                    lastIconColumn = qMax(lastIconColumn, x);
                }
            }
        }
        EXPECT_GE(firstIconRow, 10);
        EXPECT_EQ(18, lastIconRow - firstIconRow + 1);
        EXPECT_EQ(18, lastIconColumn - firstIconColumn + 1);

        QImage hoveredIcon(button->size(), QImage::Format_ARGB32_Premultiplied);
        hoveredIcon.fill(Qt::transparent);
        option.state |= QStyle::State_MouseOver;
        QPainter hoveredPainter(&hoveredIcon);
        button->style()->drawPrimitive(QStyle::PE_IndicatorTabClose, &option, &hoveredPainter, button);
        hoveredPainter.end();
        bool hasRedHoverFill = false;
        for (int y = 0; y < hoveredIcon.height() && !hasRedHoverFill; ++y)
        {
            for (int x = 0; x < hoveredIcon.width(); ++x)
            {
                if (hoveredIcon.pixelColor(x, y) == QColor(0xd9, 0x22, 0x22))
                {
                    hasRedHoverFill = true;
                    break;
                }
            }
        }
        EXPECT_TRUE(hasRedHoverFill);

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

namespace
{
class AlignmentPortEnumerator : public PortEnumerator
{
public:
    ~AlignmentPortEnumerator()
    {
        thread()->quit();
        thread()->wait();
    }
};

void checkAlignment(Qt::Orientation orientation, const char* actionName)
{
    AlignmentPortEnumerator enumerator;
    MainWindow source;
    MainWindow other;
    auto* first = new ConsoleTab(&enumerator);
    auto* second = new ConsoleTab(&enumerator);
    auto* third = new ConsoleTab(&enumerator);
    source.attachTab(first);
    source.attachTab(second);
    other.attachTab(third);
    if (orientation == Qt::Vertical)
        source.showMaximized();
    else
        source.show();
    other.show();
    QApplication::processEvents();
    const QRect available = source.screen()->availableGeometry();
    auto* action = second->findChild<QAction*>(actionName);
    ASSERT_TRUE(action);
    action->trigger();
    QApplication::processEvents();

    const QList<ConsoleTab*> tabs{first, second, third};
    QList<MainWindow*> aligned;
    for (ConsoleTab* tab : tabs)
    {
        auto* owner = qobject_cast<MainWindow*>(tab->window());
        EXPECT_TRUE(owner);
        if (!owner)
            continue;
        EXPECT_EQ(1, owner->getTabCount());
        EXPECT_TRUE(owner->isVisible());
        EXPECT_FALSE(aligned.contains(owner));
        aligned.append(owner);
    }
    ASSERT_EQ(3, aligned.size());
    for (int i = 0; i < aligned.size(); ++i)
    {
        QRect expected = available;
        const int extent = orientation == Qt::Horizontal ? available.width() : available.height();
        const int start = extent * i / aligned.size();
        const int end = extent * (i + 1) / aligned.size();
        if (orientation == Qt::Horizontal)
        {
            expected.setLeft(available.left() + start);
            expected.setWidth(end - start);
        }
        else
        {
            expected.setTop(available.top() + start);
            expected.setHeight(end - start);
        }
        EXPECT_EQ(expected, aligned.at(i)->frameGeometry());
    }

    second->setLabel("Moved");
    EXPECT_EQ(QString("Moved"), aligned.at(1)->findChild<QTabWidget*>()->tabText(0));
    EXPECT_EQ(first->getLabel(), source.findChild<QTabWidget*>()->tabText(0));
    action->trigger();
    QApplication::processEvents();
    for (MainWindow* owner : aligned)
        EXPECT_EQ(1, owner->getTabCount());

    for (MainWindow* owner : aligned)
    {
        if (owner != &source && owner != &other)
            delete owner;
    }
}
}

TEST(ConsoleTabBarTests, alignsAllOpenTabsHorizontally)
{
    checkAlignment(Qt::Horizontal, "actionAlignHorizontal");
}

TEST(ConsoleTabBarTests, alignsAllOpenTabsVertically)
{
    checkAlignment(Qt::Vertical, "actionAlignVertical");
}

TEST(ConsoleTabBarTests, alignsASingleTabWithoutCreatingAnotherWindow)
{
    AlignmentPortEnumerator enumerator;
    MainWindow window;
    auto* tab = new ConsoleTab(&enumerator);
    window.attachTab(tab);
    window.show();
    QApplication::processEvents();
    const QRect available = window.screen()->availableGeometry();
    for (const char* actionName : {"actionAlignHorizontal", "actionAlignVertical"})
    {
        auto* action = tab->findChild<QAction*>(actionName);
        ASSERT_TRUE(action);
        action->trigger();
        QApplication::processEvents();
        EXPECT_EQ(&window, tab->window());
        EXPECT_EQ(1, window.getTabCount());
        EXPECT_EQ(available, window.frameGeometry());
    }
}

namespace
{
void checkMerge(bool alignFirst)
{
    AlignmentPortEnumerator enumerator;
    MainWindow target;
    auto* other = new MainWindow;
    QList<ConsoleTab*> tabs;
    for (int i = 0; i < 4; ++i)
    {
        auto* tab = new ConsoleTab(&enumerator);
        tab->setLabel(QString::number(i));
        (i < 2 ? &target : other)->attachTab(tab);
        tabs.append(tab);
    }
    target.show();
    other->show();
    QApplication::processEvents();
    if (alignFirst)
    {
        auto* align = tabs.at(1)->findChild<QAction*>("actionAlignVertical");
        ASSERT_TRUE(align);
        align->trigger();
        QApplication::processEvents();
    }

    QList<QPointer<MainWindow>> sources;
    for (QWidget* widget : QApplication::topLevelWidgets())
    {
        auto* source = qobject_cast<MainWindow*>(widget);
        if (source && source != &target && source->isVisible())
            sources.append(source);
    }
    ASSERT_EQ(alignFirst ? 3 : 1, sources.size());

    auto* targetTabs = target.findChild<QTabWidget*>("tabWidget");
    ASSERT_TRUE(targetTabs);
    targetTabs->setCurrentWidget(tabs.at(0));
    auto* merge = tabs.at(0)->findChild<QAction*>("actionMergeWindows");
    ASSERT_TRUE(merge);
    bool inMenu = false;
    for (QObject* object : merge->associatedObjects())
    {
        auto* menu = qobject_cast<QMenu*>(object);
        inMenu |= menu && menu->actions().contains(merge);
    }
    EXPECT_TRUE(inMenu);
    merge->trigger();
    QApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QApplication::processEvents();

    EXPECT_EQ(4, target.getTabCount());
    EXPECT_EQ(tabs.at(0), targetTabs->currentWidget());
    for (const auto& source : sources)
        EXPECT_TRUE(source.isNull());
    for (ConsoleTab* tab : tabs)
    {
        EXPECT_EQ(&target, tab->window());
        const int index = targetTabs->indexOf(tab);
        EXPECT_GE(index, 0);
        EXPECT_EQ(tab->getLabel(), targetTabs->tabText(index));
    }
    tabs.at(3)->setLabel("Merged");
    EXPECT_EQ(QString("Merged"), targetTabs->tabText(targetTabs->indexOf(tabs.at(3))));
    EXPECT_EQ(tabs.at(0)->getLabel(), targetTabs->tabText(0));
    if (!alignFirst)
    {
        for (int i = 0; i < tabs.size(); ++i)
            EXPECT_EQ(tabs.at(i), targetTabs->widget(i));
    }
    merge->trigger();
    QApplication::processEvents();
    EXPECT_EQ(4, target.getTabCount());
    EXPECT_EQ(tabs.at(0), targetTabs->currentWidget());
}
}

TEST(ConsoleTabBarTests, mergesWindowsPreservingTabsAndSelection)
{
    checkMerge(false);
}

TEST(ConsoleTabBarTests, mergesPreviouslyAlignedWindows)
{
    checkMerge(true);
}
