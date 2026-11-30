QT       += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = DormSimulator
TEMPLATE = app

CONFIG += c++11

INCLUDEPATH += .

SOURCES += \
    main.cpp \
    simulatorwindow.cpp

HEADERS += \
    simulatorwindow.h

FORMS += \
    simulatorwindow.ui
