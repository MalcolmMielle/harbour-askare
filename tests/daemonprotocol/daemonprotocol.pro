TARGET = tst_daemonprotocol
TEMPLATE = app

QT += testlib network
QT -= gui
CONFIG += console testcase c++11
CONFIG -= app_bundle

INCLUDEPATH += $$PWD/../../src/askare

SOURCES += tst_daemonprotocol.cpp
HEADERS += $$PWD/../../src/askare/daemonprotocol.h
