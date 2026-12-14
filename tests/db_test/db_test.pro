QT += core sql

CONFIG += console c++11
CONFIG -= app_bundle

TEMPLATE = app
TARGET = db_test

INCLUDEPATH += ../../src

SOURCES += \
    main.cpp \
    ../../src/database/databasemanager.cpp \
    ../../src/database/devicerepository.cpp \
    ../../src/database/telemetryrepository.cpp \
    ../../src/database/alarmrepository.cpp \
    ../../src/database/commandrepository.cpp \
    ../../src/database/logrepository.cpp \
    ../../src/services/alarmservice.cpp

HEADERS += \
    ../../src/database/databasemanager.h \
    ../../src/database/devicerepository.h \
    ../../src/database/telemetryrepository.h \
    ../../src/database/alarmrepository.h \
    ../../src/database/commandrepository.h \
    ../../src/database/logrepository.h \
    ../../src/services/alarmservice.h
