#ifndef ASKARE_SYNCBRIDGE_H
#define ASKARE_SYNCBRIDGE_H

#include <QObject>
#include <QString>
#include <QVariantList>

class SyncBridge : public QObject
{
    Q_OBJECT

public:
    explicit SyncBridge(QObject *parent = nullptr)
        : QObject(parent)
    {
    }

    virtual void sync() = 0;
    virtual void push() = 0;
    virtual void logout() = 0;
    virtual void resolveKeepMine(const QString &href) = 0;
    virtual void resolveKeepTheirs(const QString &href) = 0;
    virtual bool isBusy() const = 0;
    virtual QString errorMessage() const = 0;
    virtual int conflictCount() const = 0;
    virtual QVariantList conflicts() const = 0;

signals:
    void changed();
    void busyChanged(bool busy);
    void errorMessageChanged(const QString &error);
    void conflictsChanged();
    void notice(const QString &text);
    void taskMoved(const QString &oldHref, const QString &newHref);
};

#endif
