#include <QApplication>
#include <QElapsedTimer>
#include <QDebug>
#include <QSignalSpy>
#include <QScrollBar>
#include <QStyleOptionViewItem>
#include <QTest>

#include "gmock/gmock.h"
#include "models/consolelinebuffer.h"
#include "models/highlightingsmodel.h"
#include "ui/consoleview/consoleview.h"

TEST(ConsoleLineBufferTests, append_performanceTesting)
{
    HighlightingsModel model;
    ConsoleLineBuffer lineBuffer(&model);
    ConsoleView view;
    view.show();
    view.setModel(&lineBuffer);

    QElapsedTimer timer;

    quint64 timeElapsedMin = 0xFFFFFFFFFFFFFFFF;
    quint64 timeElapsedMax = 0;
    quint64 timeElapsedTotal = 0;

    for (int i = 0; i < 10000; i++)
    {
        timer.start();
        lineBuffer.append(QByteArray("012345679012345679012345679012345679012345679012345679012345679\r\n"));
        quint64 timeElapsed = timer.nsecsElapsed();

        if (timeElapsed < timeElapsedMin)
            timeElapsedMin = timeElapsed;

        if (timeElapsed > timeElapsedMax)
            timeElapsedMax = timeElapsed;

        timeElapsedTotal += timeElapsed;
    }

    qDebug() << timeElapsedMin << timeElapsedMax << timeElapsedTotal / 10000;

    timer.start();
    int t = 0;
    for (int i = 0; i < 10000; i++)
    {
        ConsoleLine line = lineBuffer.data(lineBuffer.index(i), Qt::SizeHintRole).value<ConsoleLine>();
        t+= line.text().length() << t;
    }
    qDebug() << "TIME" << timer.nsecsElapsed();

    ASSERT_TRUE(true);
}

TEST(ConsoleLineBufferTests, append_partialLine)
{
    HighlightingsModel model;
    ConsoleLineBuffer lineBuffer(&model);
}

TEST(ConsoleLineBufferTests, updatingLastLineRelayoutsConsole)
{
    HighlightingsModel model;
    ConsoleLineBuffer lineBuffer(&model);
    ConsoleView view;
    view.setFont(QFont("Consolas", 11));
    view.setModel(&lineBuffer);
    view.setAutoScrollToBottom(false);
    view.resize(500, 300);
    view.show();
    QApplication::processEvents();
    const int initialHeight = view.visualRect(lineBuffer.index(0)).height();
    QSignalSpy changed(&lineBuffer, &QAbstractItemModel::dataChanged);

    lineBuffer.append(QByteArray(300, 'W'));
    QApplication::processEvents();
    ASSERT_EQ(1, changed.size());
    EXPECT_EQ(0, changed.at(0).at(0).value<QModelIndex>().row());
    EXPECT_GT(view.visualRect(lineBuffer.index(0)).height(), initialHeight);

    changed.clear();
    lineBuffer.append(QByteArray(1800, 'W'));
    QTest::qWait(30);
    ASSERT_EQ(1, changed.size());
    EXPECT_EQ(0, changed.at(0).at(0).value<QModelIndex>().row());
    EXPECT_GT(view.visualRect(lineBuffer.index(0)).height(), 2 * initialHeight);
    ASSERT_TRUE(view.verticalScrollBar()->isVisible());
    QStyleOptionViewItem option;
    option.rect = view.viewport()->rect();
    EXPECT_EQ(view.itemDelegate()->sizeHint(option, lineBuffer.index(0)).height(),
              view.visualRect(lineBuffer.index(0)).height());
    view.setAutoScrollToBottom(true);
    EXPECT_LE(view.visualRect(lineBuffer.index(0)).bottom(), view.viewport()->rect().bottom());
    view.setAutoScrollToBottom(false);

    changed.clear();
    lineBuffer.append(QByteArray(2100, '\b'));
    QTest::qWait(30);
    ASSERT_EQ(1, changed.size());
    EXPECT_EQ(0, changed.at(0).at(0).value<QModelIndex>().row());
    EXPECT_FALSE(view.verticalScrollBar()->isVisible());
    EXPECT_EQ(initialHeight, view.visualRect(lineBuffer.index(0)).height());

    changed.clear();
    lineBuffer.append(QByteArray(300, 'W') + '\n');
    QApplication::processEvents();
    ASSERT_EQ(1, changed.size());
    EXPECT_EQ(0, changed.at(0).at(0).value<QModelIndex>().row());
    EXPECT_GT(view.visualRect(lineBuffer.index(0)).height(), initialHeight);
}
