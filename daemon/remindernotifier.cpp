#include "remindernotifier.h"

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QVariantList>

#include <nemonotifications-qt5/notification.h>

namespace {

QString reminderText(const char *source)
{
    return QCoreApplication::translate("harbour-askare", source);
}

QVariant remoteAction(const QString &name, const QString &displayName,
                      const QString &method, const QString &href)
{
    return Notification::remoteAction(
                name, displayName, QStringLiteral("org.frapps.harbour-askare"),
                QStringLiteral("/org/frapps/harbour_askare"),
                QStringLiteral("org.frapps.harbour_askare"), method,
                QVariantList() << href);
}

QString notificationBody(const QString &dueText, const QString &parentSummary)
{
    const QString due = dueText.isEmpty() ? reminderText("Task reminder")
                                          : reminderText("Due %1").arg(dueText);
    return parentSummary.isEmpty() ? due : parentSummary + QStringLiteral(" - ") + due;
}

QVariantList notificationActions(const QString &href)
{
    return QVariantList()
            << remoteAction(QStringLiteral("default"), QString(), QStringLiteral("openTask"), href)
            << remoteAction(QStringLiteral("open"), reminderText("Open"), QStringLiteral("openTask"), href)
            << remoteAction(QStringLiteral("done"), reminderText("Done"), QStringLiteral("markTaskDone"), href);
}

}

ReminderNotifier::ReminderNotifier(QObject *parent)
    : QObject(parent)
{
}

void ReminderNotifier::publish(const QString &href, const QString &summary,
                               const QString &dueText, const QString &parentSummary)
{
    Notification *notification = new Notification(this);
    const QString body = notificationBody(dueText, parentSummary);
    notification->setAppName(QStringLiteral("Askare"));
    notification->setAppIcon(QStringLiteral("harbour-askare"));
    notification->setSummary(summary);
    notification->setBody(body);
    notification->setPreviewSummary(summary);
    notification->setPreviewBody(body);
    notification->setUrgency(Notification::Normal);
    notification->setIsTransient(false);
    notification->setHintValue(QStringLiteral("x-nemo-display-on"), true);
    notification->setHintValue(QStringLiteral("x-nemo-priority"), 120);
    notification->setRemoteActions(notificationActions(href));
    connect(notification, &Notification::closed, notification, &QObject::deleteLater);
    publishWithProfile(notification);
}

void ReminderNotifier::publishWithProfile(Notification *notification)
{
    QDBusInterface profile(QStringLiteral("com.nokia.profiled"),
                           QStringLiteral("/com/nokia/profiled"),
                           QStringLiteral("com.nokia.profiled"),
                           QDBusConnection::sessionBus());
    QDBusPendingCallWatcher *watcher = new QDBusPendingCallWatcher(
                profile.asyncCall(QStringLiteral("get_profile")), notification);
    connect(watcher, &QDBusPendingCallWatcher::finished, notification,
            [notification, watcher]() {
        const QDBusPendingReply<QString> reply = *watcher;
        if (!reply.isError() && reply.argumentAt<0>() != QLatin1String("silent")) {
            notification->setSound(QStringLiteral(
                    "/usr/share/sounds/jolla-ringtones/stereo/jolla-calendar-alarm.ogg"));
        }
        notification->publish();
        watcher->deleteLater();
    });
}
