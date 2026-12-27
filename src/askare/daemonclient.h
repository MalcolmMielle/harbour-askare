#ifndef ASKARE_DAEMONCLIENT_H
#define ASKARE_DAEMONCLIENT_H

#include <QByteArray>
#include <QJsonObject>
#include <QLocalSocket>
#include <QTimer>
#include <QVariantList>

#include "syncbridge.h"

class Config;

class DaemonClient : public SyncBridge
{
    Q_OBJECT

public:
    explicit DaemonClient(Config *config, QObject *parent = nullptr);

    void sync() override;
    void push() override;
    void logout() override;
    void resolveKeepMine(const QString &href) override;
    void resolveKeepTheirs(const QString &href) override;
    bool isBusy() const override { return m_busy; }
    QString errorMessage() const override { return m_error; }
    int conflictCount() const override { return m_conflicts.size(); }
    QVariantList conflicts() const override { return m_conflicts; }

private:
    void connectToDaemon();
    void sendReload();
    void sendMessage(const QJsonObject &message);
    void flushMessages();
    void readMessages();
    void applyMessage(const QJsonObject &message);
    void applyState(const QJsonObject &message);
    void holdRequests();
    void releaseRequests();
    void failRequests();
    void setBusy(bool busy);
    void setError(const QString &error);
    void setConflicts(const QVariantList &conflicts);

    Config *m_config;
    QLocalSocket m_socket;
    QTimer m_reconnect;
    QByteArray m_buffer;
    QList<QJsonObject> m_pending;
    QVariantList m_conflicts;
    QString m_error;
    bool m_busy;
    int m_credentialsWritesPending;
    bool m_applyingRemoteConfiguration;
};

#endif
