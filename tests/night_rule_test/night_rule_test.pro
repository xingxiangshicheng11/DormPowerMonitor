QT += core sql

CONFIG += console c++11
CONFIG -= app_bundle

TEMPLATE = app
TARGET = night_rule_test

INCLUDEPATH += ../../src

SOURCES += \
    main.cpp \
    ../../src/database/databasemanager.cpp \
    ../../src/database/alarmrepository.cpp \
    ../../src/services/alarmservice.cpp

HEADERS += \
    ../../src/database/databasemanager.h \
    ../../src/database/alarmrepository.h \
    ../../src/services/alarmservice.h
