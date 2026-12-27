#ifndef ASKARE_REMINDERNOTIFIER_H
#define ASKARE_REMINDERNOTIFIER_H

#include <QObject>
#include <QString>

class Notification;

class ReminderNotifier : public QObject
{
    Q_OBJECT

public:
    explicit ReminderNotifier(QObject *parent = nullptr);

public slots:
    void publish(const QString &href, const QString &summary, const QString &dueText,
                 const QString &parentSummary);

private:
    void publishWithProfile(Notification *notification);
};

#endif
