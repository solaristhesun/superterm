#include "gmock/gmock.h"

#include <QSerialPort>
#include <QSignalSpy>

#include "serial/portobserver.h"

TEST(PortObserverTests, detectsMissingPortWithoutOpeningIt)
{
    QSerialPort port("superterm-nonexistent-test-port");
    PortObserver observer;
    QSignalSpy disconnected(&observer, &PortObserver::disconnected);

    observer.setPort(&port);
    observer.setActive(true);

    ASSERT_TRUE(disconnected.wait(3500));
    EXPECT_FALSE(port.isOpen());
    observer.setActive(false);
}
