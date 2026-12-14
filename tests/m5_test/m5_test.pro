QT += core gui network sql

CONFIG += console c++11
CONFIG -= app_bundle

TEMPLATE = app
TARGET = m5_test

INCLUDEPATH += ../../src

SOURCES += \
    main.cpp \
    ../../src/network/framecodec.cpp \
    ../../src/network/clientsession.cpp \
    ../../src/network/tcpserver.cpp \
    ../../src/models/devicemodel.cpp \
    ../../src/services/deviceservice.cpp \
    ../../src/services/commandservice.cpp \
    ../../src/export/exportservice.cpp \
    ../../src/database/databasemanager.cpp \
    ../../src/database/devicerepository.cpp \
    ../../src/database/telemetryrepository.cpp \
    ../../src/database/commandrepository.cpp

HEADERS += \
    ../../src/network/framecodec.h \
    ../../src/network/clientsession.h \
    ../../src/network/tcpserver.h \
    ../../src/models/devicemodel.h \
    ../../src/services/deviceservice.h \
    ../../src/services/commandservice.h \
    ../../src/export/exportservice.h \
    ../../src/database/databasemanager.h \
    ../../src/database/devicerepository.h \
    ../../src/database/telemetryrepository.h \
    ../../src/database/commandrepository.h \
    ../../src/common/protocol.h
