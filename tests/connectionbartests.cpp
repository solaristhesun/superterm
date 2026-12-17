#include "gmock/gmock.h"

#include <QLineEdit>
#include <QLabel>
#include <QPushButton>
#include <QSignalSpy>

#include "ui/connectionbar.h"
#include "ui/portitemview.h"
#include "ui/portscombobox.h"

TEST(ConnectionBarTests, enablesConnectWhenPortAndBaudRateAreSelected)
{
    ConnectionBar bar;
    auto* ports = bar.findChild<PortsComboBox*>("comboPorts");
    auto* baudRates = bar.findChild<QComboBox*>("comboBaudRates");
    auto* connectButton = bar.findChild<QPushButton*>("btnConnect");
    auto* customBaudRate = bar.findChild<QLineEdit*>("lineEditBaudRate");
    ASSERT_TRUE(ports);
    ASSERT_TRUE(baudRates);
    ASSERT_TRUE(connectButton);
    ASSERT_TRUE(customBaudRate);

    EXPECT_EQ(QString("Select port"), ports->placeholderText());
    EXPECT_EQ(0, ports->count());

    ports->addItem("Test port");
    ports->setCurrentIndex(-1);
    EXPECT_FALSE(connectButton->isEnabled());
    ports->setCurrentIndex(0);
    EXPECT_FALSE(connectButton->isEnabled());
    baudRates->setCurrentIndex(1);
    EXPECT_TRUE(connectButton->isEnabled());

    QSignalSpy clicked(&bar, &ConnectionBar::connectClicked);
    connectButton->click();
    EXPECT_EQ(1, clicked.count());

    ports->setCurrentIndex(-1);
    EXPECT_FALSE(connectButton->isEnabled());
    baudRates->setCurrentIndex(baudRates->findText("custom"));
    EXPECT_FALSE(customBaudRate->isHidden());
    ports->setCurrentIndex(0);
    EXPECT_TRUE(connectButton->isEnabled());
    baudRates->setCurrentIndex(0);
    EXPECT_FALSE(connectButton->isEnabled());
    EXPECT_TRUE(customBaudRate->isHidden());

    baudRates->setCurrentIndex(1);
    ports->clear();
    EXPECT_FALSE(connectButton->isEnabled());
    ports->addItem("Test port");
    ports->setCurrentIndex(0);
    baudRates->clear();
    EXPECT_FALSE(connectButton->isEnabled());
}

TEST(ConnectionBarTests, portIndicatorDistinguishesBusyFromUnknown)
{
    PortItemView view;
    auto* indicator = view.findChild<QLabel*>("busyLabel");
    ASSERT_TRUE(indicator);
    EXPECT_EQ(QString("background-color: gray"), indicator->styleSheet());
    view.setBusyFlag(true);
    EXPECT_EQ(QString("background-color: red"), indicator->styleSheet());
    view.setBusyFlag(false);
    EXPECT_EQ(QString("background-color: gray"), indicator->styleSheet());
}
