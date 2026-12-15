QT += core sql

CONFIG += console c++11
CONFIG -= app_bundle

TEMPLATE = app
TARGET = stats_test

INCLUDEPATH += ../../src

SOURCES += \
    main.cpp \
    ../../src/database/databasemanager.cpp \
    ../../src/database/telemetryrepository.cpp \
    ../../src/services/statisticsservice.cpp

HEADERS += \
    ../../src/database/databasemanager.h \
    ../../src/database/telemetryrepository.h \
    ../../src/services/statisticsservice.h
