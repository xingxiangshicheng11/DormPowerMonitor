QT       += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

QT       += network

TARGET = DormSimulator
TEMPLATE = app

CONFIG += c++11

INCLUDEPATH += . ../src

SOURCES += \
    main.cpp \
    simulatorwindow.cpp \
    virtualdevice.cpp \
    tcpclient.cpp \
    ../src/network/framecodec.cpp

HEADERS += \
    simulatorwindow.h \
    virtualdevice.h \
    tcpclient.h \
    ../src/network/framecodec.h \
    ../src/common/protocol.h
