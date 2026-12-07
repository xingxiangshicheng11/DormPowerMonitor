QT += core
QT -= gui

CONFIG += console c++11
CONFIG -= app_bundle

TEMPLATE = app
TARGET = framecodec_test

INCLUDEPATH += ../../src

SOURCES += \
    main.cpp \
    ../../src/network/framecodec.cpp

HEADERS += \
    ../../src/network/framecodec.h \
    ../../src/common/protocol.h
