#include "gmock/gmock.h"
#include <QDataStream>
#include <QCoreApplication>
#include <QFile>
#include <QIODevice>
#include "models/highlighting.h"
#include "session/session.h"

TEST(SessionTests, testTest)
{
    Session session;
    ASSERT_TRUE(true);
}

TEST(SessionTests, missingSessionFileIsNotRestored)
{
    EXPECT_EQ(nullptr, Session::createSessionFromFile("missing-session-directory/session.session"));
}

TEST(SessionTests, serializesHighlightingsAndSessionProperties)
{
    qRegisterMetaType<Highlighting>("Highlighting");
    Session original;
    original.setDeviceName("serialization-test");
    original.setBaudRate(115200);
    original.setDataBits(8);
    original.setParity(0);
    original.setStopBits(1);
    original.setFlowControl(0);
    original.setUseTimeStamps(true);
    Highlighting highlighting;
    highlighting.pattern = "error";
    highlighting.color = QColor(Qt::red);
    original.setHighlights({QVariant::fromValue(highlighting)});

    QList<int> versions = {int(QDataStream::Qt_5_11), int(QDataStream::Qt_5_15)};
    for (int version : versions)
    {
        {
            QFile file(QCoreApplication::applicationDirPath() + "/superterm_serialization-test.session");
            ASSERT_TRUE(file.open(QIODevice::WriteOnly));
            QDataStream out(&file);
            out.setVersion(version);
            out << original;
            ASSERT_EQ(QDataStream::Ok, out.status());
        }

        Session* restored = Session::createSessionFromFile("superterm_serialization-test.session");
        ASSERT_NE(nullptr, restored);
        EXPECT_EQ(original.getDeviceName(), restored->getDeviceName());
        EXPECT_EQ(original.getBaudRate(), restored->getBaudRate());
        EXPECT_TRUE(restored->getUseTimeStamps());
        ASSERT_EQ(1, restored->getHighlights().size());
        Highlighting result = restored->getHighlights().first().value<Highlighting>();
        EXPECT_EQ(highlighting.pattern, result.pattern);
        EXPECT_EQ(highlighting.color, result.color);
        delete restored;
    }

    original.saveToFile();
    Session* restored = Session::createSessionFromFile("superterm_serialization-test.session");
    ASSERT_NE(nullptr, restored);
    ASSERT_EQ(1, restored->getHighlights().size());
    EXPECT_EQ(highlighting.pattern, restored->getHighlights().first().value<Highlighting>().pattern);
    delete restored;
}

// EOF <stefan@scheler.com>
