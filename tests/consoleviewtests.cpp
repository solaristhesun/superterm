#include <QApplication>
#include <QFile>
#include <QFontMetricsF>
#include <QImage>
#include <QPainter>
#include <QScrollBar>
#include <QStandardItemModel>
#include <QStyleOptionSlider>
#include <QStyleOptionViewItem>
#include <QTest>

#include "gmock/gmock.h"
#include "models/consoleline.h"
#include "ui/consoleview/consolelineitemdelegate.h"
#include "ui/consoleview/consoleview.h"

TEST(ConsoleViewTests, TimestampsAreEnabledByDefault)
{
    ConsoleView view;
    EXPECT_TRUE(view.timestampsEnabled());
}

TEST(ConsoleViewTests, StyledScrollbarIsWideAndUsable)
{
    QFile stylesheet(":/styles/superterm.qss");
    ASSERT_TRUE(stylesheet.open(QIODevice::ReadOnly | QIODevice::Text));

    struct RestoreStyle
    {
        QString original = qApp->styleSheet();
        ~RestoreStyle() { qApp->setStyleSheet(original); }
    } restoreStyle;
    QScrollBar otherScrollbar(Qt::Vertical);
    qApp->setStyleSheet(QString::fromUtf8(stylesheet.readAll()));

    ConsoleView view;
    QStandardItemModel model(50, 1);
    view.setModel(&model);
    view.resize(500, 300);
    view.show();
    QApplication::processEvents();

    QScrollBar* scrollbar = view.verticalScrollBar();
    ASSERT_TRUE(scrollbar->isVisible());
    EXPECT_EQ(22, scrollbar->width());
    EXPECT_EQ(22, otherScrollbar.sizeHint().width());
    ASSERT_GT(scrollbar->maximum(), scrollbar->minimum());

    QStyleOptionSlider option;
    option.initFrom(scrollbar);
    option.orientation = Qt::Vertical;
    option.minimum = scrollbar->minimum();
    option.maximum = scrollbar->maximum();
    option.sliderPosition = scrollbar->sliderPosition();
    option.sliderValue = scrollbar->value();
    option.singleStep = scrollbar->singleStep();
    option.pageStep = scrollbar->pageStep();
    const QRect down = scrollbar->style()->subControlRect(QStyle::CC_ScrollBar, &option,
                                                          QStyle::SC_ScrollBarAddLine, scrollbar);
    const QRect up = scrollbar->style()->subControlRect(QStyle::CC_ScrollBar, &option,
                                                        QStyle::SC_ScrollBarSubLine, scrollbar);
    ASSERT_TRUE(down.isValid());
    ASSERT_TRUE(up.isValid());
    QImage rendered(scrollbar->size(), QImage::Format_RGB32);
    scrollbar->render(&rendered);
    for (const QRect& button : {up, down})
    {
        QRect arrow;
        const QRect interior = button.adjusted(2, 2, -2, -2);
        for (int y = interior.top(); y <= interior.bottom(); ++y)
        {
            for (int x = interior.left(); x <= interior.right(); ++x)
            {
                const QColor color = rendered.pixelColor(x, y);
                EXPECT_GE(color.red(), 96);
                if (color.red() < 220)
                    arrow |= QRect(x, y, 1, 1);
            }
        }
        EXPECT_TRUE(arrow.isValid());
        EXPECT_LE(arrow.width(), 12);
        EXPECT_LE(arrow.height(), 12);
    }
    scrollbar->setValue(scrollbar->minimum());
    QTest::mouseClick(scrollbar, Qt::LeftButton, Qt::NoModifier, down.center());
    EXPECT_GT(scrollbar->value(), scrollbar->minimum());
    QTest::mouseClick(scrollbar, Qt::LeftButton, Qt::NoModifier, up.center());
    EXPECT_EQ(scrollbar->minimum(), scrollbar->value());
}

TEST(ConsoleViewTests, LongLinesFitWithinViewport)
{
    QFile stylesheet(":/styles/superterm.qss");
    ASSERT_TRUE(stylesheet.open(QIODevice::ReadOnly | QIODevice::Text));
    ConsoleView view;
    view.setStyleSheet(QString::fromUtf8(stylesheet.readAll()));
    QStandardItemModel model(50, 1);
    ConsoleLine line;
    for (int i = 0; i < 600; ++i)
        line.append(QLatin1Char('W'));
    model.setData(model.index(0, 0), QVariant::fromValue(line), Qt::DisplayRole);
    model.setData(model.index(0, 0), line.text().size(), Qt::SizeHintRole);
    view.setTextColor(Qt::white);
    view.setModel(&model);
    view.resize(500, 140);
    view.show();
    QApplication::processEvents();
    ASSERT_TRUE(view.verticalScrollBar()->isVisible());

    ConsoleLineItemDelegate* delegate = static_cast<ConsoleLineItemDelegate*>(view.itemDelegate());
    for (const char* family : {"Consolas", "Arial"})
    {
        view.setFont(QFont(family, 11));
        for (bool timestamps : {false, true})
        {
            view.setTimestampsEnabled(timestamps);
            for (int width : {500, 640, 900})
            {
                view.resize(width, 140);
                QApplication::processEvents();

                const int available = view.viewport()->width()
                        - (timestamps ? delegate->timestampWidth() + 6 : 0);
                const qreal textWidth = QFontMetricsF(view.font()).horizontalAdvance(line.text());
                QStyleOptionViewItem option;
                option.rect = view.viewport()->rect();
                const int height = delegate->sizeHint(option, model.index(0, 0)).height();
                const int lines = height / (QFontMetrics(view.font()).height() + 2);
                EXPECT_GE(lines * available, textWidth);
                EXPECT_EQ(height, view.visualRect(model.index(0, 0)).height());

                QImage image(view.viewport()->width() + 50, height, QImage::Format_RGB32);
                image.fill(Qt::black);
                QPainter painter(&image);
                option.rect.setHeight(height);
                delegate->paint(&painter, option, model.index(0, 0));
                painter.end();
                bool hasText = false;
                for (int y = 0; y < image.height(); ++y)
                {
                    for (int x = (timestamps ? delegate->timestampWidth() + 6 : 0);
                         x < view.viewport()->width(); ++x)
                        hasText |= image.pixel(x, y) != QColor(Qt::black).rgb();
                    for (int x = view.viewport()->width(); x < image.width(); ++x)
                        ASSERT_EQ(QColor(Qt::black).rgb(), image.pixel(x, y));
                }
                EXPECT_TRUE(hasText);
            }
        }
    }
}
