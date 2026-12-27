#ifndef ASKARE_DAEMONSERVER_H
#define ASKARE_DAEMONSERVER_H

#include <QHash>
#include <QJsonObject>
#include <QLocalServer>

#include "daemonengine.h"

class QLocalSocket;

class DaemonServer : public QObject
{
    Q_OBJECT

public:
    explicit DaemonServer(QObject *parent = nullptr);
    ~DaemonServer() override;

    bool listen();

private:
    enum PendingAction {
        NoAction,
        SyncAction,
        PushAction
    };

    void acceptConnections();
    void readMessages(QLocalSocket *socket);
    void applyMessage(const QJsonObject &message);
    void requestReload(PendingAction action);
    void startReload();
    void finishReload();
    void finishCancelledReload();
    void runPendingAction();
    void logout();
    void sendState(QLocalSocket *socket = nullptr);
    void broadcast(const QJsonObject &message);
    void send(QLocalSocket *socket, const QJsonObject &message);
    void removeSocket(QLocalSocket *socket);

    DaemonEngine m_engine;
    QLocalServer m_server;
    QHash<QLocalSocket *, QByteArray> m_buffers;
    PendingAction m_pendingAction;
    bool m_pushAlsoRequested;
    bool m_reloading;
    bool m_reloadAgain;
    bool m_reloadCancelled;
};

#endif
