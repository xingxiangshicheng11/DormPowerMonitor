QT       += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

QT       += network sql charts

TARGET = DormPowerMonitor
TEMPLATE = app

CONFIG += c++11

DEFINES += QT_DEPRECATED_WARNINGS

INCLUDEPATH += src src/ui src/models

SOURCES += \
    main.cpp \
    src/ui/mainwindow.cpp \
    src/ui/pages/pagebase.cpp \
    src/ui/pages/overviewpage.cpp \
    src/ui/pages/devicemanagementpage.cpp \
    src/ui/pages/roomdetailpage.cpp \
    src/ui/pages/trendpage.cpp \
    src/ui/pages/alarmpage.cpp \
    src/ui/pages/historypage.cpp \
    src/ui/pages/logpage.cpp \
    src/ui/pages/settingspage.cpp \
    src/models/devicemodel.cpp \
    src/models/devicefilterproxymodel.cpp \
    src/network/framecodec.cpp \
    src/network/clientsession.cpp \
    src/network/tcpserver.cpp \
    src/services/deviceservice.cpp

HEADERS += \
    src/ui/mainwindow.h \
    src/ui/pages/pagebase.h \
    src/ui/pages/overviewpage.h \
    src/ui/pages/devicemanagementpage.h \
    src/ui/pages/roomdetailpage.h \
    src/ui/pages/trendpage.h \
    src/ui/pages/alarmpage.h \
    src/ui/pages/historypage.h \
    src/ui/pages/logpage.h \
    src/ui/pages/settingspage.h \
    src/models/devicemodel.h \
    src/models/devicefilterproxymodel.h \
    src/network/framecodec.h \
    src/network/clientsession.h \
    src/network/tcpserver.h \
    src/services/deviceservice.h \
    src/common/protocol.h

FORMS += \
    ui/mainwindow.ui
