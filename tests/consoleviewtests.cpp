#include <QApplication>
#include <QFontMetricsF>
#include <QImage>
#include <QPainter>
#include <QScrollBar>
#include <QStandardItemModel>
#include <QStyleOptionViewItem>

#include "gmock/gmock.h"
#include "models/consoleline.h"
#include "ui/consoleview/consolelineitemdelegate.h"
#include "ui/consoleview/consoleview.h"

TEST(ConsoleViewTests, LongLinesFitWithinViewport)
{
    ConsoleView view;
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
