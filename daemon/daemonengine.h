#ifndef ASKARE_DAEMONENGINE_H
#define ASKARE_DAEMONENGINE_H

#include <QObject>

#include "askare/calendarmodel.h"
#include "askare/config.h"
#include "askare/reminders.h"
#include "askare/session.h"
#include "askare/smartlistmodel.h"
#include "askare/store.h"
#include "askare/taskmodel.h"
#include "remindernotifier.h"

class DaemonEngine : public QObject
{
    Q_OBJECT

public:
    explicit DaemonEngine(QObject *parent = nullptr);

    Config *config() { return &m_config; }
    Session *session() { return &m_session; }

private:
    Config m_config;
    Store m_store;
    CalendarModel m_calendars;
    TaskModel m_tasks;
    SmartListModel m_smartLists;
    Session m_session;
    Reminders m_reminders;
    ReminderNotifier m_notifier;
};

#endif
