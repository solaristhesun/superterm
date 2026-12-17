!equals(QT_MAJOR_VERSION, 6): error(superterm tests require Qt 6)

QT       += core gui serialport network widgets testlib

CONFIG += c++17
DEFINES += REVISION=0 SUPERTERM_VERSION=2020.10a

TARGET = supertermtests
CONFIG += console
CONFIG -= app_bundle

TEMPLATE = app

INCLUDEPATH += \
    googletest \
    googletest/include \
    googlemock \
    googlemock/include \
    .. \
    ../src \
    ../contrib

SOURCES += \
    googletest/src/gtest-all.cc \
    googlemock/src/gmock-all.cc \
    sessiontests.cpp \
    portobservertests.cpp \
    portendpointtests.cpp \
    connectionbartests.cpp \
    consoletabbartests.cpp \
    main.cpp \
    statusbarframetests.cpp \
    highlightingsmodeltests.cpp \
    consolelinebuffertests.cpp \
    consoleviewtests.cpp

SOURCES += \
    ../src/session/session.cpp \
    ../src/session/serializableobject.cpp \
    ../src/serial/portobserver.cpp \
    ../src/serial/portenumerator.cpp \
    ../src/serial/serialportinfo.cpp \
    ../src/serial/portendpoint.cpp \
    ../src/ipc/message.cpp \
    ../src/ipc/messagecodec.cpp \
    ../src/misc/globals.cpp \
    ../src/misc/softwareversion.cpp \
    ../src/ui/statusbarframe.cpp \
    ../src/ui/mainwindow.cpp \
    ../src/ui/consoletabwidget.cpp \
    ../src/ui/consoletab.cpp \
    ../src/ui/consoletabbar.cpp \
    ../src/ui/consoletabfactory.cpp \
    ../src/ui/consoletabmenu.cpp \
    ../src/ui/logfilepanel.cpp \
    ../src/ui/renametabframe.cpp \
    ../src/ui/notificationbar.cpp \
    ../src/ui/connectionbar.cpp \
    ../src/ui/portscombobox.cpp \
    ../src/ui/portitemdelegate.cpp \
    ../src/ui/portitemview.cpp \
    ../src/ui/highlightingsframe.cpp \
    ../src/ui/widgets/clickablelabel.cpp \
    ../src/models/highlightingsmodel.cpp \
    ../src/models/consolelinebuffer.cpp \
    ../src/models/consoleline.cpp \
    ../src/ui/consoleview/consoleview.cpp \
    ../src/ui/consoleview/consolelineitemdelegate.cpp \
    ../contrib/waitingspinnerwidget/waitingspinnerwidget.cpp

HEADERS += \
    ../src/session/session.h \
    ../src/session/serializableobject.h \
    ../src/serial/portobserver.h \
    ../src/serial/portenumerator.h \
    ../src/serial/serialportinfo.h \
    ../src/serial/portendpoint.h \
    ../src/ui/statusbarframe.h \
    ../src/ui/mainwindow.h \
    ../src/ui/consoletabwidget.h \
    ../src/ui/consoletab.h \
    ../src/ui/consoletabbar.h \
    ../src/ui/consoletabfactory.h \
    ../src/ui/consoletabmenu.h \
    ../src/ui/logfilepanel.h \
    ../src/ui/renametabframe.h \
    ../src/ui/notificationbar.h \
    ../src/ui/connectionbar.h \
    ../src/ui/portscombobox.h \
    ../src/ui/portitemdelegate.h \
    ../src/ui/portitemview.h \
    ../src/ui/highlightingsframe.h \
    ../src/ui/widgets/clickablelabel.h \
    ../src/models/highlightingsmodel.h \
    ../src/models/consolelinebuffer.h \
    ../src/models/consoleline.h \
    ../src/ui/consoleview/consoleview.h \
    ../src/ui/consoleview/consolelineitemdelegate.h \
    ../contrib/waitingspinnerwidget/waitingspinnerwidget.h

FORMS += \
    ../src/ui/statusbarframe.ui \
    ../src/ui/mainwindow.ui \
    ../src/ui/consoletab.ui \
    ../src/ui/logfilepanel.ui \
    ../src/ui/renametabframe.ui \
    ../src/ui/notificationbar.ui \
    ../src/ui/connectionbar.ui \
    ../src/ui/portitemview.ui \
    ../src/ui/highlightingsframe.ui \
    ../src/ui/consoleview/consoleview.ui \

RESOURCES += ../superterm.qrc
