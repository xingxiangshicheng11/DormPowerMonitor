QT += core

CONFIG += console c++11
CONFIG -= app_bundle

TEMPLATE = app
TARGET = config_test

INCLUDEPATH += ../../src

SOURCES += \
    main.cpp \
    ../../src/common/appconfig.cpp

HEADERS += \
    ../../src/common/appconfig.h \
    ../../src/common/protocol.h
