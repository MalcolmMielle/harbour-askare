#include "daemonengine.h"

DaemonEngine::DaemonEngine(QObject *parent)
    : QObject(parent)
    , m_calendars(&m_store)
    , m_tasks(&m_store)
    , m_smartLists(&m_config, &m_tasks, &m_store)
    , m_session(&m_config, &m_store, &m_calendars, &m_tasks, &m_smartLists,
                nullptr, nullptr, true)
    , m_reminders(&m_store)
{
    connect(&m_reminders, &Reminders::due, &m_notifier, &ReminderNotifier::publish);
}
