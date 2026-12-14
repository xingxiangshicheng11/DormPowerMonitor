QT += core gui network sql

CONFIG += console c++11
CONFIG -= app_bundle

TEMPLATE = app
TARGET = e2e_test

INCLUDEPATH += ../../src ../../simulator

SOURCES += \
    main.cpp \
    ../../src/network/framecodec.cpp \
    ../../src/network/clientsession.cpp \
    ../../src/network/tcpserver.cpp \
    ../../src/models/devicemodel.cpp \
    ../../src/services/deviceservice.cpp \
    ../../src/database/databasemanager.cpp \
    ../../src/database/devicerepository.cpp \
    ../../src/database/telemetryrepository.cpp \
    ../../simulator/virtualdevice.cpp \
    ../../simulator/tcpclient.cpp

HEADERS += \
    ../../src/network/framecodec.h \
    ../../src/network/clientsession.h \
    ../../src/network/tcpserver.h \
    ../../src/models/devicemodel.h \
    ../../src/services/deviceservice.h \
    ../../src/database/databasemanager.h \
    ../../src/database/devicerepository.h \
    ../../src/database/telemetryrepository.h \
    ../../src/common/protocol.h \
    ../../simulator/virtualdevice.h \
    ../../simulator/tcpclient.h
