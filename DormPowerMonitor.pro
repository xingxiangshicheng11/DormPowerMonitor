QT       += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

QT       += network sql charts

TARGET = DormPowerMonitor
TEMPLATE = app

CONFIG += c++11

DEFINES += QT_DEPRECATED_WARNINGS

INCLUDEPATH += src

SOURCES += \
    main.cpp \
    src/ui/mainwindow.cpp

HEADERS += \
    src/ui/mainwindow.h

FORMS += \
    ui/mainwindow.ui
