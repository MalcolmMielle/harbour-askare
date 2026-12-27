TARGET = askare-daemon
TEMPLATE = app

QT += core gui network sql dbus
CONFIG += console c++11 link_pkgconfig
CONFIG -= app_bundle

PKGCONFIG += sailfishsecrets
PKGCONFIG += nemonotifications-qt5

INCLUDEPATH += $$PWD/../src \
    $$PWD/../src/askare \
    $$PWD

isEmpty(APP_VERSION): APP_VERSION = 0.0-devel
DEFINES += APP_VERSION=\\\"$$APP_VERSION\\\"

SOURCES += \
    $$PWD/main.cpp \
    $$PWD/daemonengine.cpp \
    $$PWD/daemonserver.cpp \
    $$PWD/remindernotifier.cpp \
    $$PWD/../src/askare/calendarmodel.cpp \
    $$PWD/../src/askare/config.cpp \
    $$PWD/../src/askare/davclient.cpp \
    $$PWD/../src/askare/davxml.cpp \
    $$PWD/../src/askare/defaultlist.cpp \
    $$PWD/../src/askare/httpclient.cpp \
    $$PWD/../src/askare/ics.cpp \
    $$PWD/../src/askare/loginflow.cpp \
    $$PWD/../src/askare/markdown.cpp \
    $$PWD/../src/askare/recurrence.cpp \
    $$PWD/../src/askare/reminders.cpp \
    $$PWD/../src/askare/secretsstore.cpp \
    $$PWD/../src/askare/session.cpp \
    $$PWD/../src/askare/sharedtext.cpp \
    $$PWD/../src/askare/smartlistmodel.cpp \
    $$PWD/../src/askare/store.cpp \
    $$PWD/../src/askare/taskedit.cpp \
    $$PWD/../src/askare/taskmodel.cpp \
    $$PWD/../src/askare/url.cpp

HEADERS += \
    $$PWD/daemonengine.h \
    $$PWD/daemonserver.h \
    $$PWD/remindernotifier.h \
    $$PWD/../src/askare/calendarmodel.h \
    $$PWD/../src/askare/config.h \
    $$PWD/../src/askare/davclient.h \
    $$PWD/../src/askare/davxml.h \
    $$PWD/../src/askare/defaultlist.h \
    $$PWD/../src/askare/httpclient.h \
    $$PWD/../src/askare/ics.h \
    $$PWD/../src/askare/loginflow.h \
    $$PWD/../src/askare/markdown.h \
    $$PWD/../src/askare/recurrence.h \
    $$PWD/../src/askare/reminders.h \
    $$PWD/../src/askare/secretsstore.h \
    $$PWD/../src/askare/session.h \
    $$PWD/../src/askare/sharedtext.h \
    $$PWD/../src/askare/smartlistmodel.h \
    $$PWD/../src/askare/store.h \
    $$PWD/../src/askare/syncbridge.h \
    $$PWD/../src/askare/taskedit.h \
    $$PWD/../src/askare/taskmodel.h \
    $$PWD/../src/askare/types.h \
    $$PWD/../src/askare/url.h

target.path = /usr/bin
INSTALLS += target

service.files = $$PWD/askare-daemon.service
service.path = /usr/lib/systemd/user
INSTALLS += service
