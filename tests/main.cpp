#include <QApplication>
#include <QLocalSocket>
#include <QTimer>

#include "gmock/gmock.h"
#include "ipc/messagecodec.h"

int main(int argc, char **argv)
{
    if (argc == 7 && QString::fromLocal8Bit(argv[1]).startsWith("superterm-test-"))
    {
        QCoreApplication app(argc, argv);
        QLocalSocket socket;
        QObject::connect(&socket, &QLocalSocket::readyRead, &socket, [&socket]() {
            const QByteArray data = socket.readAll();
            if (data == MessageCodec::encodeSignal(Message::CancelConSig))
                socket.disconnectFromServer();
            else
                socket.write(data);
        });
        QObject::connect(&socket, &QLocalSocket::disconnected, &app, &QCoreApplication::quit);
        QObject::connect(&socket, &QLocalSocket::errorOccurred, &app, &QCoreApplication::quit);
        QTimer::singleShot(10000, &app, &QCoreApplication::quit);
        socket.connectToServer("serial:" + QString::fromLocal8Bit(argv[1]));
        return app.exec();
    }

    QApplication app(argc, argv);
    ::testing::InitGoogleMock(&argc, argv);
    return RUN_ALL_TESTS();
}

// EOF <stefan@scheler.com>
