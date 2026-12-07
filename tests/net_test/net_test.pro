QT += core gui network

CONFIG += console c++11
CONFIG -= app_bundle

TEMPLATE = app
TARGET = net_test

INCLUDEPATH += ../../src

SOURCES += \
    main.cpp \
    ../../src/network/framecodec.cpp \
    ../../src/network/clientsession.cpp \
    ../../src/network/tcpserver.cpp \
    ../../src/models/devicemodel.cpp \
    ../../src/services/deviceservice.cpp

HEADERS += \
    ../../src/network/framecodec.h \
    ../../src/network/clientsession.h \
    ../../src/network/tcpserver.h \
    ../../src/models/devicemodel.h \
    ../../src/services/deviceservice.h \
    ../../src/common/protocol.h
