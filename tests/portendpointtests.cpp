#include "gmock/gmock.h"

#include <QSignalSpy>
#include <QUuid>

#include "serial/portendpoint.h"
#include "session/session.h"

TEST(PortEndpointTests, tracksOpenPortAndReconnectionWithoutProbing)
{
    const QString portName = "superterm-test-" + QUuid::createUuid().toString(QUuid::Id128);
    Session session;
    session.setDeviceName(portName);
    session.setBaudRate(115200);
    session.setDataBits(8);
    session.setParity(0);
    session.setStopBits(1);
    session.setFlowControl(0);

    PortEndpoint endpoint;
    QSignalSpy connected(&endpoint, &PortEndpoint::connected);
    QSignalSpy received(&endpoint, &PortEndpoint::readyRead);
    QSignalSpy disconnected(&endpoint, &PortEndpoint::disconnected);

    EXPECT_FALSE(PortEndpoint::isPortInUse(portName));
    endpoint.connectEndpoint(&session);
    EXPECT_FALSE(PortEndpoint::isPortInUse(portName));
    ASSERT_TRUE(connected.wait(5000));
    EXPECT_TRUE(PortEndpoint::isPortInUse(portName));
    EXPECT_FALSE(PortEndpoint::isPortInUse(portName + "-other"));
#if defined(Q_OS_WIN)
    EXPECT_TRUE(PortEndpoint::isPortInUse(portName.toUpper()));
#endif

    endpoint.writeSignal(Message::IsConSig);
    ASSERT_TRUE(received.wait(5000));
    EXPECT_FALSE(PortEndpoint::isPortInUse(portName));

    endpoint.writeSignal(Message::DoneConSig);
    ASSERT_TRUE(received.wait(5000));
    EXPECT_TRUE(PortEndpoint::isPortInUse(portName));

    endpoint.writeSignal(Message::CancelConSig);
    ASSERT_TRUE(disconnected.wait(5000));
    EXPECT_FALSE(PortEndpoint::isPortInUse(portName));

    endpoint.connectEndpoint(&session);
    ASSERT_TRUE(connected.wait(5000));
    EXPECT_TRUE(PortEndpoint::isPortInUse(portName));
    endpoint.disconnectEndpoint();
    EXPECT_FALSE(PortEndpoint::isPortInUse(portName));
    ASSERT_TRUE(disconnected.wait(5000));
}
